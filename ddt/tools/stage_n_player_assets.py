"""Stage an experimental N-player allocation profile (2..16) from local source files.

Generalises stage_four_player_assets.py. Does not modify installed archives.
Extracted game assets stay local; this generator describes changes without
checking proprietary game data into source (ADR 0025).

Everything here is an experiment profile. The memory model is a HYPOTHESIS:
the engine reads the instance block size from data (CONFIRMED by static
analysis of BlockControllerImpl::CreateNewInstanceNew), but whether N copies
fit the heap is only answered by in-game measurement rounds.
"""
import argparse
from copy import deepcopy
from dataclasses import dataclass, asdict
import hashlib
import json
from pathlib import Path
import shutil
import sys
import xml.etree.ElementTree as ET

sys.path.insert(0, str(Path(__file__).resolve().parent))
from stage_four_player_assets import GAME_XML_SHA, prop, scalar  # noqa: E402  (pinned inputs and helpers)

ROOT = Path(__file__).resolve().parent.parent
MIN_PLAYERS, MAX_PLAYERS = 2, 16
BASE_PLAYERS = 2
BASE_BLOCK_BYTES = 1126400            # the two-player instance block budget in the shipped data
ORIGINAL_PACKAGE_PATH = '/Assets/tpp/pack/player/game_object/two_players_game_obj.fpk'
PACKAGE_DIR = '/Assets/tpp/pack/player/game_object/'
FOX_DIR = '/Assets/tpp/level_asset/chara/player/game_object/'
CLS_CONTROLLER = 'TppPlayer2BlockControllerData'


def block_size_bytes(players, model='linear', margin=1.0):
    """Instance block budget for N players.

    linear: base + (N-2) * base/2. This reproduces the four-player hypothesis (2,252,800).
    flat:   always the two-player base (control: tests whether the budget even matters).
    A margin above 1.0 scales the result; the result is rounded up to a 4 KiB page.
    """
    if not MIN_PLAYERS <= players <= MAX_PLAYERS:
        raise ValueError(f'players must be {MIN_PLAYERS}..{MAX_PLAYERS}')
    if model == 'linear':
        raw = BASE_BLOCK_BYTES + (players - BASE_PLAYERS) * (BASE_BLOCK_BYTES // 2)
    elif model == 'flat':
        raw = BASE_BLOCK_BYTES
    else:
        raise ValueError('unknown memory model')
    if not 1.0 <= margin <= 4.0:
        raise ValueError('margin must be 1.0..4.0')
    raw = int(raw * margin)
    return (raw + 4095) // 4096 * 4096


@dataclass(frozen=True)
class Profile:
    players: int
    block_bytes: int
    model: str
    margin: float
    game_object_package: str
    controller_package: str
    game_object_fox2: str
    controller_fox2: str
    additional_parts_count: int

    @staticmethod
    def make(players, model='linear', margin=1.0, block_bytes=None):
        if not MIN_PLAYERS <= players <= MAX_PLAYERS:
            raise ValueError(f'players must be {MIN_PLAYERS}..{MAX_PLAYERS}')
        size = block_bytes if block_bytes is not None else block_size_bytes(players, model, margin)
        if size < BASE_BLOCK_BYTES or size % 4096:
            raise ValueError('block size must be a multiple of 4096 and at least the two-player base')
        tag = f'n{players:02d}'
        return Profile(players, size, 'explicit' if block_bytes is not None else model, margin,
                       f'mgs_coop_{tag}_players_game_obj', f'mgs_coop_{tag}_player_controller',
                       f'mgs_coop_{tag}_players_game_obj.fox2', f'mgs_coop_{tag}_player_controller.fox2',
                       players - 1)

    @property
    def game_object_fpk_path(self):
        return PACKAGE_DIR + self.game_object_package + '.fpk'

    @property
    def controller_fpk_path(self):
        return PACKAGE_DIR + self.controller_package + '.fpk'


def apply_profile(game_tree, controller_tree, profile):
    """Pure transformation of the two decoded XML trees. Returns the change list.

    Refuses anything but the reviewed two-player originals, so a changed game
    build fails loudly instead of producing a silently wrong package.
    """
    n = profile.players
    changes = [scalar(game_tree, 'GameObject', name, 2, n) for name in ('totalCount', 'realizedCount')]
    changes.append(scalar(controller_tree, CLS_CONTROLLER, 'configuration_partsBlockCount', 2, n))
    changes.append(scalar(controller_tree, CLS_CONTROLLER, 'instanceSettings_instanceBlockSize',
                          BASE_BLOCK_BYTES, profile.block_bytes))
    changes.append(scalar(controller_tree, CLS_CONTROLLER, 'instanceSettings_instancePackagePath',
                          ORIGINAL_PACKAGE_PATH, profile.game_object_fpk_path))
    for name in ('instanceSettings_partsTypeNames', 'instanceSettings_partsTypeInitial'):
        node = prop(controller_tree, CLS_CONTROLLER, name)
        entries = node.findall('containerEntry')
        if node.get('arraySize') != '2' or len(entries) != 2 or any(e.text != 'PLTypeNormal' for e in entries):
            raise ValueError(f'Unreviewed {name} array')
        for _ in range(n - 2):
            node.append(deepcopy(entries[0]))
        node.set('arraySize', str(n))
        changes.append(dict(entity=CLS_CONTROLLER, property=name, before=2, after=n))
    return changes


def measurement_sheet(players_list, model='linear', margin=1.0):
    """The ordered in-game rounds. Stop at the first failure and report it."""
    rows = []
    for n in players_list:
        p = Profile.make(n, model, margin)
        rows.append(dict(round=len(rows) + 1, players=n, block_bytes=p.block_bytes,
                         package=p.game_object_package,
                         record=['scene loads', 'bodies realized (count)', 'free heap before/after',
                                 'frame time at idle', 'crash or hang', 'log file name']))
    return rows


def stage(extracted, upstream, output, profile):
    inventory = json.loads((extracted / 'inventory.json').read_text())
    packages = [p for p in inventory['packages'] if p['path'].endswith('/two_players_game_obj.fpkd')]
    if len(packages) != 1 or packages[0]['sha256'] != '8c8e557bf2d8ccaec0450b27e6bfd81d53fd02c8e7f62d5d507b8f4b040b1efa':
        raise ValueError('Unexpected or ambiguous original player package')
    package = packages[0]
    package_path = extracted / package['saved_as']
    if hashlib.sha256(package_path.read_bytes()).hexdigest() != package['sha256']:
        raise ValueError('Extracted package changed')
    source = extracted / package['entries'][0]['xml']
    if hashlib.sha256(source.read_bytes()).hexdigest() != GAME_XML_SHA:
        raise ValueError('Decoded player XML changed; re-extract and inspect')
    relative = ('moddata/coop_essentials/coop_essentials_fpkd/Assets/tpp/level_asset/chara/player/'
                'game_object/two_player2_instances.fox2.xml')
    controller = upstream / relative
    reference_manifest = json.loads((ROOT / 'third_party/dynamite/player-asset-source.json').read_text())
    if hashlib.sha256(controller.read_bytes()).hexdigest() != reference_manifest['controller_sha256']:
        raise ValueError('Unreviewed Dynamite controller source')
    game_tree, controller_tree = ET.parse(source), ET.parse(controller)
    changes = apply_profile(game_tree, controller_tree, profile)
    output = output.resolve()
    build = (ROOT / 'build').resolve()
    if not output.is_relative_to(build) or output == build:
        raise ValueError('Stage directory must be beneath project build directory')
    output.mkdir()  # Refuse to replace an existing experiment.
    files = []
    for filename, tree, internal in (
            (f'n{profile.players:02d}_players_game_obj.fox2.xml', game_tree, FOX_DIR + profile.game_object_fox2),
            (f'n{profile.players:02d}_player_controller.fox2.xml', controller_tree, FOX_DIR + profile.controller_fox2)):
        ET.indent(tree, space='  ')
        path = output / filename
        tree.write(path, encoding='utf-8', xml_declaration=False)
        files.append(dict(xml=filename, internal_path=internal, sha256=hashlib.sha256(path.read_bytes()).hexdigest()))
    shutil.copyfile(ROOT / 'third_party/dynamite/LICENSE', output / 'DYNAMITE-LICENSE')
    manifest = dict(experiment='n_actor_allocation_candidate', players=profile.players, profile=asdict(profile),
                    files=files, changes=changes, source_package_sha256=package['sha256'],
                    dynamite=reference_manifest, installed=False, runtime_verified=False,
                    limitations=['Instance memory budget scaling is an unverified hypothesis.',
                                 'Additional parts count (players - 1) and shared motion budgets are unverified for this N.',
                                 'Parts, motion loading, engine session slots and mission integration remain unverified.',
                                 'Binary round-trip validation does not establish live actor allocation.',
                                 'Generated game-derived assets are local experimental data, not a release.'])
    (output / 'stage.json').write_text(json.dumps(manifest, indent=2) + '\n', encoding='utf-8')
    return manifest


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest='cmd', required=True)
    s = sub.add_parser('stage', help='stage one profile from extracted local files')
    s.add_argument('--players', type=int, required=True)
    s.add_argument('--extracted', type=Path, required=True)
    s.add_argument('--upstream', type=Path, default=ROOT / 'work/upstream-dynamite')
    s.add_argument('--output', type=Path, required=True)
    s.add_argument('--model', choices=('linear', 'flat'), default='linear')
    s.add_argument('--margin', type=float, default=1.0)
    s.add_argument('--block-bytes', type=int, default=None)
    m = sub.add_parser('sheet', help='print the measurement rounds as JSON')
    m.add_argument('--rounds', default='2,3,4,8,16')
    m.add_argument('--model', choices=('linear', 'flat'), default='linear')
    m.add_argument('--margin', type=float, default=1.0)
    args = parser.parse_args(argv)
    if args.cmd == 'sheet':
        print(json.dumps(measurement_sheet([int(x) for x in args.rounds.split(',')], args.model, args.margin), indent=2))
        return 0
    profile = Profile.make(args.players, args.model, args.margin, args.block_bytes)
    result = stage(args.extracted, args.upstream, args.output, profile)
    print(f"Staged {len(result['changes'])} allocation edits for {profile.players} players; not installed or runtime verified")
    return 0


if __name__ == '__main__':
    sys.exit(main())
