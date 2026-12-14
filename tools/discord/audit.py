#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
# Copyright (C) 2026 Hound Protocol and contributors
"""Audit a Discord server, read only: safety settings, risky permissions, bots, webhooks, invites, and how far
the server is from tools/discord/blueprint.json. Writes a Markdown report and changes nothing.

Needs Python 3.8+ (standard library) and a bot in the server. The bot needs View Channels, Manage Server (for
invites and integrations) and Manage Webhooks to see everything; Administrator, as for setup.py, covers it.
The token is read from DISCORD_BOT_TOKEN and is never printed or saved.

Usage:
  python3 tools/discord/audit.py SERVER_ID [--out discord-audit.md]
"""
import json, os, pathlib, sys

sys.path.insert(0, str(pathlib.Path(__file__).parent))
import setup as S  # the same API client, rate limiting and error messages as the setup script

P = {"Administrator": 1 << 3, "Manage Server": 1 << 5, "Manage Roles": 1 << 28, "Manage Channels": 1 << 4,
     "Manage Webhooks": 1 << 29, "Mention @everyone": 1 << 17, "Kick": 1 << 1, "Ban": 1 << 2,
     "Timeout": 1 << 40, "Manage Messages": 1 << 13, "View Audit Log": 1 << 7, "Manage Nicknames": 1 << 27,
     "Manage Expressions": 1 << 30, "Manage Events": 1 << 33, "Manage Threads": 1 << 34}
POWER = sum(P.values())
VERIFY = ["none", "low (verified email)", "medium (5 minutes on Discord)", "high (10 minutes in server)", "highest (verified phone)"]
FILTER = ["off", "members without roles", "everyone"]


def names(perm):
    v = int(perm)
    return [n for n, b in P.items() if v & b]


def soft(d, method, path):
    """GET that returns None instead of stopping when the bot lacks a permission."""
    try:
        return d.call(method, path)
    except SystemExit as e:
        return {"__error__": str(e).splitlines()[0]}


def audit(d, gid):
    g = d.call("GET", f"/guilds/{gid}?with_counts=true")
    roles = d.call("GET", f"/guilds/{gid}/roles")
    chans = d.call("GET", f"/guilds/{gid}/channels")
    hooks = soft(d, "GET", f"/guilds/{gid}/webhooks")
    invites = soft(d, "GET", f"/guilds/{gid}/invites")
    integ = soft(d, "GET", f"/guilds/{gid}/integrations")
    everyone = next(r for r in roles if r["id"] == gid)
    byid = {r["id"]: r for r in roles}
    high, warn, ok, out = [], [], [], []

    # server safety settings
    vl, mfa, ecf = g.get("verification_level", 0), g.get("mfa_level", 0), g.get("explicit_content_filter", 0)
    (ok if vl >= 2 else warn).append(f"Verification level: **{VERIFY[vl]}**" + ("" if vl >= 2 else ". Blueprint: medium or higher (Server Settings → Safety Setup)."))
    (ok if mfa else warn).append("2FA required for moderation: **" + ("on" if mfa else "off") + "**" + ("" if mfa else ". Turn on in Safety Setup; moderators then need 2FA."))
    (ok if ecf >= 1 else warn).append(f"Explicit media filter: **{FILTER[ecf]}**")
    if g.get("default_message_notifications", 0) == 0:
        warn.append("Default notifications are **all messages**: switch to **only @mentions** so members are not flooded.")
    feats = g.get("features", [])
    (ok if "COMMUNITY" in feats else warn).append("Community features: **" + ("on" if "COMMUNITY" in feats else "off") + "**")

    # roles
    ev = names(everyone["permissions"])
    risky_ev = [n for n in ev if n in ("Administrator", "Manage Server", "Manage Roles", "Manage Channels", "Manage Webhooks", "Mention @everyone", "Kick", "Ban", "Timeout", "Manage Messages")]
    (high if risky_ev else ok).append("@everyone permissions: " + (", ".join(f"**{n}**" for n in risky_ev) + " (remove: every member and every new join has these)" if risky_ev else "no moderation or management powers"))
    for r in sorted(roles, key=lambda r: -r["position"]):
        if r["id"] == gid:
            continue
        pw = names(r["permissions"])
        if not pw:
            continue
        who = "bot/integration role" if r.get("managed") else "role"
        line = f"{who} **{r['name']}**: {', '.join(pw)}"
        if "Administrator" in pw:
            (high if r.get("managed") else warn).append(line + (". A bot with Administrator: remove it or its Administrator unless you trust it fully (a setup bot should be kicked after setup)." if r.get("managed") else ". Administrator bypasses every channel permission; keep it to the owner."))
        elif r.get("managed"):
            warn.append(line + ". Check you still use this bot.")
        else:
            out.append(line)

    # channels whose blueprint says read only, but @everyone can send
    ro = {c["name"] for cat in S.BP["categories"] for c in cat.get("channels", []) if cat["access"] == "read_only" or c.get("access") == "read_only"}
    for c in chans:
        if c["type"] == S.TEXT and c["name"] in ro:
            o = next((o for o in c.get("permission_overwrites", []) if o["id"] == gid), None)
            if not o or not int(o["deny"]) & S.SEND:
                warn.append(f"#{c['name']} should be read only, but @everyone can post there (setup.py fixes it)")

    # webhooks, invites, integrations
    cname = {c["id"]: c["name"] for c in chans}
    if isinstance(hooks, dict):
        warn.append(f"Webhooks not visible ({hooks['__error__']}). Give the bot Manage Webhooks.")
    else:
        for h in hooks:
            out.append(f"webhook **{h.get('name')}** posts in #{cname.get(h.get('channel_id'), '?')}, made by {h.get('user', {}).get('username', 'an app')}. Anyone with its URL can post: delete it if unused")
    if isinstance(invites, dict):
        warn.append(f"Invites not visible ({invites['__error__']}).")
    else:
        for i in invites:
            perm = not i.get("max_age") and not i.get("max_uses")
            (warn if perm else out).append(f"invite **{i['code']}** to #{i.get('channel', {}).get('name', '?')} by {i.get('inviter', {}).get('username', '?')}: "
                                          + ("never expires, unlimited uses" if perm else f"{i.get('uses', 0)} uses so far"))
    if isinstance(integ, dict):
        warn.append(f"Integrations not visible ({integ['__error__']}). Give the bot Manage Server.")
    else:
        for i in integ:
            out.append(f"integration **{i.get('name')}** ({i.get('type')})")

    # distance from the blueprint
    rn = {r["name"] for r in roles}
    def olds(s):
        w = s.get("was") or []
        return [w] if isinstance(w, str) else w
    miss_roles = [s["name"] for s in S.BP["roles"] if s["name"] not in rn and not any(w in rn for w in olds(s))]
    have_cats = {c["name"].lower() for c in chans if c["type"] == S.CATEGORY}
    have_text = {c["name"].lower() for c in chans if c["type"] == S.TEXT}
    miss_cats = [c["name"] for c in S.BP["categories"] if c["name"].lower() not in have_cats and (c.get("was") or "").lower() not in have_cats]
    miss_text = [c["name"] for cat in S.BP["categories"] for c in cat.get("channels", []) if c["name"] not in have_text]
    extra_text = sorted(n for n in have_text if n not in {c["name"] for cat in S.BP["categories"] for c in cat.get("channels", [])})

    md = [f"# Discord audit: {g['name']}", "",
          f"Members: about {g.get('approximate_member_count', '?')} ({g.get('approximate_presence_count', '?')} online) · Roles: {len(roles) - 1} · Channels: {len(chans)}",
          "Read only: nothing was changed. Blueprint: `tools/discord/blueprint.json` · Guide: `Lexicon/discord.md`", ""]
    for title, items in [("Fix first", high), ("Should fix", warn), ("Good", ok), ("Review (powers, webhooks, invites, apps)", out)]:
        md += [f"## {title}", ""] + ([f"- {x}" for x in items] or ["- nothing"]) + [""]
    md += ["## Distance from the blueprint", "",
           f"- Missing roles: {', '.join(miss_roles) or 'none'}",
           f"- Missing categories: {', '.join(miss_cats) or 'none'}",
           f"- Missing channels: {', '.join('#' + c for c in miss_text) or 'none'}",
           f"- Channels not in the blueprint (setup.py leaves them alone): {', '.join('#' + c for c in extra_text) or 'none'}",
           "", "Next: `python3 tools/discord/setup.py SERVER_ID` (dry run), read it, then add `--apply`.", ""]
    return "\n".join(md), len(high), len(warn)


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    out = sys.argv[sys.argv.index("--out") + 1] if "--out" in sys.argv else "discord-audit.md"
    args = [a for a in args if a != out]
    if len(args) != 1 or not args[0].isdigit():
        sys.exit(__doc__)
    token = os.environ.get("DISCORD_BOT_TOKEN", "").strip()
    if not token:
        sys.exit("Set the DISCORD_BOT_TOKEN environment variable first (see Lexicon/discord.md).")
    md, h, w = audit(S.Discord(token), args[0])
    pathlib.Path(out).write_text(md, encoding="utf-8")
    print(f"Audit written to {out}: {h} to fix first, {w} should fix. Nothing on the server was changed.")


if __name__ == "__main__":
    main()
