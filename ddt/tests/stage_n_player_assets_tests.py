"""Host tests for tools/stage_n_player_assets.py with synthetic XML (no game data)."""
import sys
import unittest
import xml.etree.ElementTree as ET
from copy import deepcopy
from pathlib import Path

TOOLS = Path(__file__).resolve().parent.parent / 'tools'
sys.path.insert(0, str(TOOLS))
import stage_n_player_assets as sn  # noqa: E402
import stage_four_player_assets as s4  # noqa: E402


def prop(name, entries, array=False):
    items = ''.join(f'<containerEntry>{e}</containerEntry>' for e in entries)
    extra = f' arraySize="{len(entries)}"' if array else ''
    return f'<property name="{name}"{extra}>{items}</property>'


def game_xml():
    return ET.ElementTree(ET.fromstring(
        '<root><entities><entity class="GameObject"><staticProperties>'
        + prop('totalCount', [2]) + prop('realizedCount', [2])
        + '</staticProperties></entity></entities></root>'))


def controller_xml():
    return ET.ElementTree(ET.fromstring(
        '<root><entities><entity class="TppPlayer2BlockControllerData"><staticProperties>'
        + prop('configuration_partsBlockCount', [2])
        + prop('instanceSettings_instanceBlockSize', [1126400])
        + prop('instanceSettings_instancePackagePath', [sn.ORIGINAL_PACKAGE_PATH])
        + prop('instanceSettings_partsTypeNames', ['PLTypeNormal'] * 2, True)
        + prop('instanceSettings_partsTypeInitial', ['PLTypeNormal'] * 2, True)
        + '</staticProperties></entity></entities></root>'))


def values(tree, cls, name):
    node = tree.find(f".//entity[@class='{cls}']/staticProperties/property[@name='{name}']")
    return node, [e.text for e in node.findall('containerEntry')]


class BlockModel(unittest.TestCase):
    def test_four_players_reproduces_the_existing_hypothesis(self):
        self.assertEqual(sn.block_size_bytes(4), 2252800)

    def test_two_players_is_the_shipped_base(self):
        self.assertEqual(sn.block_size_bytes(2), sn.BASE_BLOCK_BYTES)

    def test_monotonic_page_aligned_and_bounded(self):
        prev = 0
        for n in range(2, 17):
            size = sn.block_size_bytes(n)
            self.assertGreater(size, prev)
            self.assertEqual(size % 4096, 0)
            prev = size
        self.assertEqual(sn.block_size_bytes(16), 1126400 + 14 * 563200)   # 9,011,200 bytes

    def test_flat_control_and_margin(self):
        self.assertEqual(sn.block_size_bytes(16, 'flat'), sn.BASE_BLOCK_BYTES)
        self.assertGreaterEqual(sn.block_size_bytes(8, margin=1.5), int(sn.block_size_bytes(8) * 1.5))

    def test_rejects_bad_inputs(self):
        for bad in (1, 17, 0, -3):
            with self.assertRaises(ValueError):
                sn.block_size_bytes(bad)
        with self.assertRaises(ValueError):
            sn.block_size_bytes(4, 'nope')
        with self.assertRaises(ValueError):
            sn.block_size_bytes(4, margin=0.5)
        with self.assertRaises(ValueError):
            sn.block_size_bytes(4, margin=9)


class ProfileNaming(unittest.TestCase):
    def test_names_are_unique_and_distinct_from_the_original(self):
        names = {sn.Profile.make(n).game_object_package for n in range(2, 17)}
        self.assertEqual(len(names), 15)
        for n in range(2, 17):
            p = sn.Profile.make(n)
            self.assertNotEqual(p.game_object_fpk_path, sn.ORIGINAL_PACKAGE_PATH)
            self.assertEqual(p.additional_parts_count, n - 1)

    def test_explicit_block_bytes_validated(self):
        self.assertEqual(sn.Profile.make(8, block_bytes=8 * 1024 * 1024).block_bytes, 8388608)
        with self.assertRaises(ValueError):
            sn.Profile.make(8, block_bytes=1000)            # below base and unaligned
        with self.assertRaises(ValueError):
            sn.Profile.make(8, block_bytes=1126400 + 1)     # unaligned


class ApplyProfile(unittest.TestCase):
    def test_every_count_from_two_to_sixteen(self):
        for n in range(2, 17):
            g, c = game_xml(), controller_xml()
            p = sn.Profile.make(n)
            changes = sn.apply_profile(g, c, p)
            self.assertEqual(len(changes), 7)
            self.assertEqual(values(g, 'GameObject', 'totalCount')[1], [str(n)])
            self.assertEqual(values(g, 'GameObject', 'realizedCount')[1], [str(n)])
            cls = sn.CLS_CONTROLLER
            self.assertEqual(values(c, cls, 'configuration_partsBlockCount')[1], [str(n)])
            self.assertEqual(values(c, cls, 'instanceSettings_instanceBlockSize')[1], [str(p.block_bytes)])
            self.assertEqual(values(c, cls, 'instanceSettings_instancePackagePath')[1], [p.game_object_fpk_path])
            for name in ('instanceSettings_partsTypeNames', 'instanceSettings_partsTypeInitial'):
                node, vals = values(c, cls, name)
                self.assertEqual(node.get('arraySize'), str(n))
                self.assertEqual(vals, ['PLTypeNormal'] * n)

    def test_four_players_matches_the_existing_four_player_generator(self):
        g1, c1 = game_xml(), controller_xml()
        sn.apply_profile(g1, c1, sn.Profile.make(4))
        g2, c2 = game_xml(), controller_xml()
        for name in ('totalCount', 'realizedCount'):
            s4.scalar(g2, 'GameObject', name, 2, 4)
        cls = 'TppPlayer2BlockControllerData'
        s4.scalar(c2, cls, 'configuration_partsBlockCount', 2, 4)
        s4.scalar(c2, cls, 'instanceSettings_instanceBlockSize', 1126400, 2252800)
        s4.scalar(c2, cls, 'instanceSettings_instancePackagePath', sn.ORIGINAL_PACKAGE_PATH, 'X')
        for name in ('instanceSettings_partsTypeNames', 'instanceSettings_partsTypeInitial'):
            node = s4.prop(c2, cls, name)
            entries = node.findall('containerEntry')
            node.extend([deepcopy(entries[0]), deepcopy(entries[0])])
            node.set('arraySize', '4')
        self.assertEqual(ET.tostring(g1.getroot()), ET.tostring(g2.getroot()))
        # Same controller except the package path value, which is the profile's own name.
        for t in (c1, c2):
            node, _ = values(t, cls, 'instanceSettings_instancePackagePath')
            node.find('containerEntry').text = 'X'
        self.assertEqual(ET.tostring(c1.getroot()), ET.tostring(c2.getroot()))

    def test_refuses_unreviewed_originals(self):
        g, c = game_xml(), controller_xml()
        values(g, 'GameObject', 'totalCount')[0].find('containerEntry').text = '3'
        with self.assertRaises(ValueError):
            sn.apply_profile(g, c, sn.Profile.make(4))
        g, c = game_xml(), controller_xml()
        node, _ = values(c, sn.CLS_CONTROLLER, 'instanceSettings_partsTypeNames')
        node.findall('containerEntry')[1].text = 'PLTypeOther'
        with self.assertRaises(ValueError):
            sn.apply_profile(g, c, sn.Profile.make(4))
        g, c = game_xml(), controller_xml()
        values(c, sn.CLS_CONTROLLER, 'instanceSettings_instanceBlockSize')[0].find('containerEntry').text = '999'
        with self.assertRaises(ValueError):
            sn.apply_profile(g, c, sn.Profile.make(4))


class Sheet(unittest.TestCase):
    def test_rounds_are_ordered_and_complete(self):
        rows = sn.measurement_sheet([2, 3, 4, 8, 16])
        self.assertEqual([r['players'] for r in rows], [2, 3, 4, 8, 16])
        self.assertEqual([r['round'] for r in rows], [1, 2, 3, 4, 5])
        self.assertTrue(all(r['block_bytes'] % 4096 == 0 for r in rows))
        self.assertEqual(rows[-1]['block_bytes'], sn.block_size_bytes(16))


if __name__ == '__main__':
    unittest.main(verbosity=1)
