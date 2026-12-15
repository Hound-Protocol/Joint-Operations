# SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
# Copyright (C) 2026 Hound Protocol and contributors
# Added by Joint Operations (ADR 0041); not part of upstream DDT.
#
# Builds the player zip from a CI build, in the layout tools/package.ps1 -Friend makes
# (launcher exe + dinput8.dll in the root, mgs-coop\ with README, package.json and licences),
# WITHOUT the hidden-game worker receipt that -Friend demands. package.json says so:
# build.source = "ci_build_no_receipt". Contains no game files; the runtime archive is built
# on each player's PC from their own game files and is never bundled (hard rule 1).
param(
    [Parameter(Mandatory)][string]$BuildDir,   # folder holding dinput8.dll and DiamondDogsTogether.exe
    [Parameter(Mandatory)][string]$OutDir
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
# Pins copied from tools/package.ps1 (game build 1.0.15.4); keep in step with it.
$version = '0.15.5'
$archiveSha256 = '87BBE82BB1E907CF405200155DA2794BF7E1F5A3D45BF66426A38CDD31A91F96'
$archiveBytes = 16333824
$executableSha256 = '085C2F82D1C963C40B3D2D55786661DFEE2B18CBBF388A710C00FA76C5E9BB45'
$steamDllSha256 = '08BD0152356E5619EE56A6714AC951B6800DBB21821693A4EFAF85278442C60A'
$launcherName = 'DiamondDogsTogether.exe'
$licenses = @(
    @{ path = 'third_party/dynamite/LICENSE'; name = 'DYNAMITE-LICENSE' },
    @{ path = 'third_party/minhook/LICENSE.txt'; name = 'MinHook-LICENSE.txt' },
    @{ path = 'third_party/imgui/LICENSE.txt'; name = 'ImGui-LICENSE.txt' },
    @{ path = 'third_party/tpp-mod/LICENSE'; name = 'tpp-mod-LICENSE' },
    @{ path = 'THIRD_PARTY_NOTICES.md'; name = 'THIRD_PARTY_NOTICES.md' }
)
function Sha([string]$p) { (Get-FileHash -LiteralPath $p -Algorithm SHA256).Hash }
$stage = Join-Path $OutDir 'package'
$mod = Join-Path $stage 'mgs-coop'
New-Item -ItemType Directory -Force $mod | Out-Null
Copy-Item (Join-Path $BuildDir $launcherName) $stage
Copy-Item (Join-Path $BuildDir 'dinput8.dll') $stage
foreach ($l in $licenses) { Copy-Item (Join-Path $root $l.path) (Join-Path $mod $l.name) }
$readme = [IO.File]::ReadAllText((Join-Path $PSScriptRoot 'package-readme-player.txt')).Replace('@VERSION@', $version)
if ($readme.Contains('@')) { throw 'package-readme-player.txt has an unknown placeholder.' }
if ($readme -match '[^\x00-\x7F]') { throw 'README is not ASCII.' }
[IO.File]::WriteAllText((Join-Path $mod 'README.txt'), $readme.Replace("`r`n", "`n").Replace("`n", "`r`n"), [Text.Encoding]::ASCII)
$files = @()
foreach ($t in @($launcherName, 'dinput8.dll') + @($licenses | ForEach-Object { 'mgs-coop/' + $_.name }) + @('mgs-coop/README.txt')) {
    $files += @([ordered]@{ source = $t; target = $t; sha256 = (Sha (Join-Path $stage $t)) })
}
$manifest = [ordered]@{
    product = 'mgs-coop-local-package'; version = $version; prepared_utc = [DateTime]::UtcNow.ToString('o')
    layout = 'drop-in'; flavor = 'friend-play'
    executable_sha256 = $executableSha256; steam_dll_sha256 = $steamDllSha256
    files = $files
    runtime_archive = [ordered]@{ target = 'mgs-coop/mgs-coop-player-runtime.dat'; sha256 = $archiveSha256; bytes = $archiveBytes; built_by = $launcherName }
    scope = 'Joint Operations CI build of the DDT drop-in package: extract into the MGSV game folder (a copy for first tests) and run DiamondDogsTogether.exe. Contains no game-derived files; the runtime archive is built on the player''s PC from their own game files. NOT RUN IN A GAME YET.'
    build = [ordered]@{ source = 'ci_build_no_receipt'; profile = 'Release'; loader_sha256 = (Sha (Join-Path $stage 'dinput8.dll')); launcher_sha256 = (Sha (Join-Path $stage $launcherName)) }
}
[IO.File]::WriteAllText((Join-Path $mod 'package.json'), ($manifest | ConvertTo-Json -Depth 6) + "`n", [Text.UTF8Encoding]::new($false))
$bad = @(Get-ChildItem $stage -File -Recurse | Where-Object { $_.Extension -in '.bat', '.cmd', '.ps1', '.psm1', '.dat' -or $_.Name -like 'link-secret*' })
if ($bad.Count) { throw "Package would contain $($bad[0].Name)." }
$zip = Join-Path $OutDir "JointOperations-ddt-$version-ci.zip"
Compress-Archive -Path (Join-Path $stage '*') -DestinationPath $zip -Force
Write-Host ("zip " + (Sha $zip) + "  " + (Split-Path -Leaf $zip))
