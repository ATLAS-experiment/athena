#!/usr/bin/env python3

# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

import os
import tempfile
import unittest
from array import array
from unittest.mock import patch

import PyUtils.acmdlib as acmdlib
from PyUtils.RootUtils import RootFileDumper, _getLeaf, import_root
from PyUtils.scripts import diff_root_files


class DiffRootFormatsTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.root = import_root()
        cls.tmpdir = tempfile.TemporaryDirectory()
        cls.tree = os.path.join(cls.tmpdir.name, 'tree.root')
        cls.ntuple = os.path.join(cls.tmpdir.name, 'ntuple.root')
        cls.reversed = os.path.join(cls.tmpdir.name, 'reversed.root')
        cls.different = os.path.join(cls.tmpdir.name, 'different.root')
        cls.extra = os.path.join(cls.tmpdir.name, 'extra.root')
        cls.make_tree()
        cls.make_ntuple(cls.ntuple, (1, 2))
        cls.make_ntuple(cls.reversed, (2, 1))
        cls.make_ntuple(cls.different, (1, 2), 0.001)
        cls.make_ntuple(cls.extra, (1, 2), extra=True)

    @classmethod
    def tearDownClass(cls):
        cls.tmpdir.cleanup()

    @classmethod
    def make_tree(cls, fname=None, selected=None):
        root = cls.root
        f = root.TFile.Open(fname or cls.tree, 'RECREATE')
        tree = root.TTree('CollectionTree', 'CollectionTree')
        event = array('Q', [0])
        large = array('Q', [0])
        values = root.std.vector('float')()
        tree.Branch('EventInfoAuxDyn.eventNumber', event, 'eventNumber/l')
        tree.Branch('TestAuxDyn.large', large, 'large/l')
        tree.Branch('TestAuxDyn.value', values)
        for i in (1, 2):
            event[0] = i
            large[0] = 2**63 + i
            values.clear()
            if selected is None or selected == i:
                values.push_back(i)
            tree.Fill()
        tree.Write()
        f.Close()

    @classmethod
    def make_ntuple(cls, fname, order, delta=0, extra=False, selected=None):
        root = cls.root
        model = root.RNTupleModel.CreateBare()
        model.MakeField['std::uint64_t']('EventInfoAuxDyn:eventNumber')
        model.MakeField['std::uint64_t']('TestAuxDyn:large')
        model.MakeField['std::vector<float>']('TestAuxDyn:value')
        if extra:
            model.MakeField['std::vector<int>']('DataHeader')
        with root.RNTupleWriter.Recreate(model, 'EventData', fname) as writer:
            entry = writer.CreateEntry()
            for i in order:
                entry['EventInfoAuxDyn:eventNumber'] = i
                entry['TestAuxDyn:large'] = 2**63 + i
                entry['TestAuxDyn:value'].clear()
                if selected is None or selected == i:
                    entry['TestAuxDyn:value'].push_back(i + delta)
                writer.Fill(entry)

    def compare(self, old, new, *options):
        args = acmdlib.ACMD_PARSER.parse_args(
            ['diff-root', old, new, '--mode', 'summary', *options])
        with patch.object(diff_root_files.msg, 'error'), \
             patch.object(diff_root_files.msg, 'warning'):
            return diff_root_files.main(args)

    def test_formats_and_event_order(self):
        for old, new in ((self.tree, self.ntuple), (self.ntuple, self.tree),
                         (self.tree, self.tree), (self.ntuple, self.ntuple)):
            with self.subTest(old=old, new=new):
                self.assertEqual(self.compare(old, new), 0)
        self.assertEqual(self.compare(self.tree, self.ntuple, '-t', 'CollectionTree'), 0)
        self.assertEqual(self.compare(self.tree, self.ntuple, '-t', 'EventData'), 0)
        self.assertEqual(self.compare(self.tree, self.reversed), 2)
        self.assertEqual(self.compare(self.tree, self.reversed, '--order-trees'), 0)
        with self.assertRaises(AttributeError):
            self.compare(self.ntuple, self.ntuple, '-t', 'CollectionTree')

    def test_ordered_events_with_missing_values(self):
        tree = os.path.join(self.tmpdir.name, 'missing-tree.root')
        ntuple = os.path.join(self.tmpdir.name, 'missing-ntuple.root')
        self.make_tree(tree, selected=2)
        self.make_ntuple(ntuple, (2, 1), selected=1, delta=1)
        self.assertEqual(self.compare(
            tree, ntuple, '--order-trees', '--branches-of-interest', 'TestAuxDyn.value'), 2)

    def test_normalized_name_collision(self):
        fname = os.path.join(self.tmpdir.name, 'collision.root')
        f = self.root.TFile.Open(fname, 'RECREATE')
        tree = self.root.TTree('CollectionTree', 'CollectionTree')
        value = self.root.std.vector('int')()
        tree.Branch('A-B', value)
        tree.Branch('A_B', value)
        tree.Fill()
        tree.Write()
        f.Close()
        with self.assertRaisesRegex(ValueError, 'Ambiguous branch names'):
            self.compare(fname, self.ntuple)

    def test_integer_leaf_signedness(self):
        fname = os.path.join(self.tmpdir.name, 'integers.root')
        f = self.root.TFile.Open(fname, 'RECREATE')
        tree = self.root.TTree('CollectionTree', 'CollectionTree')
        unsigned = array('L', [0, 0])
        unsigned[0] = (1 << (8 * unsigned.itemsize)) - 1
        signed = array('l', [-1])
        unsigned64 = array('Q', [2**64 - 1])
        tree.Branch('unsigned', unsigned, 'unsigned[2]/g')
        tree.Branch('signed', signed, 'signed/G')
        tree.Branch('unsigned64', unsigned64, 'unsigned64/l')
        tree.Fill()
        tree.GetEntry(0)
        self.assertEqual(_getLeaf(tree.GetLeaf('unsigned')), (unsigned[0], 0))
        self.assertEqual(_getLeaf(tree.GetLeaf('signed')), -1)
        self.assertEqual(_getLeaf(tree.GetLeaf('unsigned64')), 2**64 - 1)
        f.Close()

    def test_character_fields(self):
        root = self.root
        tree_file = os.path.join(self.tmpdir.name, 'chars-tree.root')
        ntuple_file = os.path.join(self.tmpdir.name, 'chars-ntuple.root')
        f = root.TFile.Open(tree_file, 'RECREATE')
        tree = root.TTree('CollectionTree', 'CollectionTree')
        signed = array('b', [0])
        unsigned = array('B', [0])
        plain = array('b', [0])
        changed = array('b', [1])
        text = array('b', [65])
        tree.Branch('CharsAuxDyn.signed', signed, 'signed/B')
        tree.Branch('CharsAuxDyn.unsigned', unsigned, 'unsigned/b')
        tree.Branch('CharsAuxDyn.plain', plain, 'plain/B')
        tree.Branch('CharsAuxDyn.changed', changed, 'changed/B')
        tree.Branch('CharsAuxDyn.text', text, 'text/B')
        values = [(0, 0), (1, 1), (127, 127), (-1, 255), (-128, 128)]
        plain_signed = bool(root.std.numeric_limits('char').is_signed)
        for signed_value, unsigned_value in values:
            signed[0], unsigned[0] = signed_value, unsigned_value
            plain[0] = signed_value if plain_signed else min(unsigned_value, 127)
            tree.Fill()
        tree.Write()
        f.Close()

        model = root.RNTupleModel.CreateBare()
        model.MakeField['signed char']('CharsAuxDyn:signed')
        model.MakeField['unsigned char']('CharsAuxDyn:unsigned')
        model.MakeField['char']('CharsAuxDyn:plain')
        model.MakeField['signed char']('CharsAuxDyn:changed')
        model.MakeField['std::string']('CharsAuxDyn:text')
        root.gInterpreter.Declare('''
            #include <ROOT/REntry.hxx>
            void setDiffRootTestChar(ROOT::REntry& entry, int value) {
                *entry.GetPtr<char>("CharsAuxDyn:plain") = static_cast<char>(value);
            }
        ''')
        with root.RNTupleWriter.Recreate(model, 'EventData', ntuple_file) as writer:
            entry = writer.CreateEntry()
            for signed_value, unsigned_value in values:
                entry['CharsAuxDyn:signed'] = signed_value
                entry['CharsAuxDyn:unsigned'] = unsigned_value
                root.setDiffRootTestChar(entry, signed_value if plain_signed else min(unsigned_value, 127))
                entry['CharsAuxDyn:changed'] = 0
                entry['CharsAuxDyn:text'].assign('A')
                writer.Fill(entry)

        dumper = RootFileDumper(ntuple_file, 'EventData')
        for name, expected in (('signed', -1), ('unsigned', 255), ('plain', -1 if plain_signed else 127),
                               ('text', 'A')):
            result = list(dumper.dump('EventData', [3], [f'CharsAuxDyn:{name}']))
            self.assertEqual(result, [('EventData', 3, [f'CharsAuxDyn:{name}'], expected)])

        for old, new in ((tree_file, ntuple_file), (ntuple_file, tree_file)):
            self.assertEqual(self.compare(
                old, new, '--branches-of-interest', 'CharsAuxDyn.signed',
                'CharsAuxDyn.unsigned', 'CharsAuxDyn.plain'), 0)
            self.assertEqual(self.compare(
                old, new, '--branches-of-interest', 'CharsAuxDyn.changed'), 2)
            self.assertEqual(self.compare(
                old, new, '--branches-of-interest', 'CharsAuxDyn.text'), 2)

    def test_differences_filters_and_tolerances(self):
        self.assertEqual(self.compare(self.tree, self.different), 2)
        self.assertEqual(self.compare(
            self.tree, self.different,
            '--tolerances', '{"TestAuxDyn.value": [0, 0.01]}'), 0)
        self.assertEqual(self.compare(self.tree, self.extra, '--exact-branches'), 2)
        self.assertEqual(self.compare(
            self.tree, self.extra, '--exact-branches',
            '--ignore-leaves', 'DataHeader'), 0)
        self.assertEqual(self.compare(
            self.tree, self.different, '--branches-of-interest', 'TestAuxDyn.large'), 0)
        self.assertEqual(self.compare(
            self.tree, self.ntuple, '--branches-of-interest', 'missing'), 2)


if __name__ == '__main__':
    unittest.main()
