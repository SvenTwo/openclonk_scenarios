import hashlib
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch

from ocworld.checkout import engine_checkout
from ocworld.packaging import pack_scenario

REPO = engine_checkout()


class PackagingTests(unittest.TestCase):
    def source(self,directory):
        source=Path(directory)/'Source.ocs';source.mkdir()
        (source/'Scenario.txt').write_text('[Head]\nTitle=Archive test\n')
        (source/'MapFg.bmp').write_bytes(b'index bytes\x00\xff')
        (source/'System.ocg').mkdir()
        (source/'System.ocg/Test.c').write_text('global func Test() { return true; }\n')
        return source

    def fake_repo(self,directory):
        repo=Path(directory)/'repo';(repo/'build').mkdir(parents=True)
        (repo/'build/c4group').write_text('mock executable')
        return repo

    def test_actual_archive_roundtrip_preserves_source(self):
        if not (REPO/'build/c4group').is_file():self.skipTest('c4group not built')
        with tempfile.TemporaryDirectory() as temp:
            source=self.source(temp);destination=Path(temp)/'Distribution.ocs'
            before={str(p.relative_to(source)):p.read_bytes() for p in source.rglob('*') if p.is_file()}
            result=pack_scenario(source,destination,REPO)
            self.assertTrue(source.is_dir());self.assertTrue(destination.is_file())
            self.assertTrue(result['roundtrip_verified']);self.assertEqual(result['file_count'],3)
            self.assertEqual(result['sha256'],hashlib.sha256(destination.read_bytes()).hexdigest())
            self.assertEqual(before,{str(p.relative_to(source)):p.read_bytes() for p in source.rglob('*') if p.is_file()})
            self.assertFalse(list(Path(temp).glob('.ocworld-pack-*')))

    def test_refuse_existing_same_inside_and_bad_suffix(self):
        with tempfile.TemporaryDirectory() as temp:
            source=self.source(temp)
            existing=Path(temp)/'Existing.ocs';existing.write_bytes(b'keep')
            for dest in (source,existing,source/'Child.ocs',Path(temp)/'Wrong.zip'):
                with self.subTest(dest=dest),self.assertRaises(ValueError):
                    pack_scenario(source,dest,REPO)
            self.assertEqual(existing.read_bytes(),b'keep')

    def test_zero_exit_without_archive_is_failure(self):
        with tempfile.TemporaryDirectory() as temp:
            source=self.source(temp);destination=Path(temp)/'Distribution.ocs'
            with patch('ocworld.packaging.subprocess.run',return_value=subprocess.CompletedProcess([],0,'','Pack failed')):
                with self.assertRaisesRegex(ValueError,'nonempty archive'):
                    pack_scenario(source,destination,self.fake_repo(temp))
            self.assertFalse(destination.exists());self.assertTrue(source.is_dir())

    def test_roundtrip_mismatch_does_not_publish(self):
        with tempfile.TemporaryDirectory() as temp:
            source=self.source(temp);destination=Path(temp)/'Distribution.ocs'
            def fake_run(command,**kwargs):
                if '-t' in command:Path(command[-1]).write_bytes(b'fake archive')
                else:
                    directory=Path(command[1]);directory.unlink();directory.mkdir()
                    (directory/'Scenario.txt').write_text('altered')
                return subprocess.CompletedProcess(command,0,'','')
            with patch('ocworld.packaging.subprocess.run',side_effect=fake_run):
                with self.assertRaisesRegex(ValueError,'roundtrip mismatch'):
                    pack_scenario(source,destination,self.fake_repo(temp))
            self.assertFalse(destination.exists());self.assertTrue(source.is_dir())

    def test_reject_source_symlinks(self):
        with tempfile.TemporaryDirectory() as temp:
            source = self.source(temp)
            try:
                (source/'link').symlink_to(source/'Scenario.txt')
            except OSError as error:
                if getattr(error, 'winerror', None) != 1314:
                    raise
                self.skipTest('Creating symlinks requires Windows developer mode or elevation')
            with self.assertRaisesRegex(ValueError,'symlink'):
                pack_scenario(source,Path(temp)/'Distribution.ocs',self.fake_repo(temp))


if __name__=='__main__':unittest.main()
