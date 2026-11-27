import hashlib, json, shutil, subprocess, sys, tempfile, unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
PACKAGE=ROOT/'force_plugin/dist/TROLLfx - VST - ASR10 FX Collection'
TOOLS=ROOT/'force_plugin/tools'
sys.path.insert(0,str(TOOLS))
import build_release, install_package

def candidate_fixture(parent):
    package=Path(parent)/'candidate';shutil.copytree(PACKAGE,package)
    for name in ('INTEGRATION_STATUS','factory-playback-status.json'):
        (package/name).unlink(missing_ok=True)
    manifest_path=package/'release-manifest.json';manifest=json.loads(manifest_path.read_text())
    manifest.update({'release_state':'candidate','playable':False});manifest.pop('playable_marker',None)
    manifest_path.write_text(json.dumps(manifest,indent=2)+'\n')
    (package/'INSTALL.txt').write_text('BUILD CANDIDATE ONLY — NOT PLAYABLE / DO NOT INSTALL.\n')
    build_release.create_checksums(package)
    return package

class ReleaseInfraTests(unittest.TestCase):
    def test_touchscreen_first_qlink_normalizer_preserves_sdk_map_structure(self):
        names=[f'Q-Link {number}' for number in range(1,17)]
        qlinks={'Screen Mode Q-Links':{'version':4,'map':[
            {'Tab':1,'SubTab':1,'Bank Direction':'Column','Q-Links':{name:index for index,name in enumerate(names)}},
            {'Tab':2,'SubTab':1,'Bank Direction':'Column','Q-Links':{name:index+16 for index,name in enumerate(names)}},
        ]},'Program Mode Q-Links':{name:index for index,name in enumerate(names)}}
        build_release.unassign_hardware_qlinks(qlinks)
        self.assertEqual([entry['Tab'] for entry in qlinks['Screen Mode Q-Links']['map']],[1,2])
        self.assertTrue(all(value==-1 for entry in qlinks['Screen Mode Q-Links']['map']
                            for value in entry['Q-Links'].values()))
        self.assertTrue(all(value==-1 for value in qlinks['Program Mode Q-Links'].values()))
        self.assertEqual(build_release.locked_hardware_qlink_maps(qlinks),[[-1]*16,[-1]*16])

    def test_sdk_discovery_finds_valid_checkout(self):
        try: sdk=build_release.discover_sdk(None)
        except RuntimeError as exc: self.skipTest(str(exc))
        self.assertTrue((sdk/'tools/build.py').is_file())
        self.assertTrue((sdk/'framework/mpc_plugin.h').is_file())

    def test_sdk_migration_patch_uses_isolated_verified_overlay(self):
        try: sdk=build_release.discover_sdk(None)
        except RuntimeError as exc: self.skipTest(str(exc))
        base_hash=build_release.digest(sdk/'framework/mpc_plugin.h')
        with tempfile.TemporaryDirectory() as tmp:
            overlay,commit=build_release.make_patched_sdk_overlay(sdk)
            try:
                self.assertEqual(commit,build_release.SDK_BASE_COMMIT)
                self.assertEqual(build_release.digest(overlay/'framework/mpc_plugin.h'),
                                 build_release.SDK_HEADER_PATCHED_SHA256)
                self.assertEqual(build_release.digest(sdk/'framework/mpc_plugin.h'),base_hash)
            finally: shutil.rmtree(overlay,ignore_errors=True)

    def test_candidate_destination_refuses_to_replace_existing_files(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp);existing=build_release.immutable_candidate_path(root,'1.2.3','abcdef0123456789','fixed')
            existing.mkdir(parents=True);sentinel=existing/'keep.txt';sentinel.write_text('preserve me')
            with self.assertRaises(FileExistsError):
                build_release.immutable_candidate_path(root,'1.2.3','abcdef0123456789','fixed')
            self.assertEqual(sentinel.read_text(),'preserve me')

    def test_candidate_manifest_and_package_checksums(self):
        with tempfile.TemporaryDirectory() as tmp:
            package=candidate_fixture(tmp);m=json.loads((package/'release-manifest.json').read_text())
            self.assertEqual(m['release_state'],'candidate');self.assertFalse(m['playable'])
            expected={}
            for line in (package/'SHA256SUMS').read_text().splitlines():
                h,name=line.split('  ',1);expected[name]=h
            actual={p.relative_to(package).as_posix() for p in package.rglob('*') if p.is_file() and p.name!='SHA256SUMS'}
            self.assertEqual(set(expected),actual)
            for name,h in expected.items():self.assertEqual(hashlib.sha256((package/name).read_bytes()).hexdigest(),h)

    def test_candidate_refused_without_creating_install_root(self):
        with tempfile.TemporaryDirectory() as tmp:
            target=Path(tmp)/'VST2 Plugins'
            package=candidate_fixture(tmp)
            with self.assertRaisesRegex(ValueError,'no DSP integration marker'):install_package.verify(package)
            p=subprocess.run([sys.executable,str(TOOLS/'install_package.py'),str(package),str(target)],text=True,capture_output=True)
            self.assertEqual(p.returncode,2,p.stdout+p.stderr);self.assertFalse(target.exists())

    def test_rollback_preserves_removed_folder(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp)/'VST2 Plugins';active=root/'TROLLfx - VST - ASR10 FX Collection';active.mkdir(parents=True)
            (active/'plugin.json').write_text(json.dumps({'name':'ASR10 FX Collection','manufacturer':'TROLLfx'}))
            p=subprocess.run([sys.executable,str(TOOLS/'rollback_package.py'),str(root)],text=True,capture_output=True)
            self.assertEqual(p.returncode,0,p.stdout+p.stderr)
            self.assertFalse(active.exists())
            preserved=list(root.glob('.removed-TROLLfx - VST - ASR10 FX Collection-*'))
            self.assertEqual(len(preserved),1)
            self.assertTrue((preserved[0]/'plugin.json').is_file())

    def test_failed_dsp_report_cannot_write_marker(self):
        with tempfile.TemporaryDirectory() as tmp:
            report=Path(tmp)/'report.json';report.write_text(json.dumps({'schema':'trollfx-force-dsp-integration-report-v1','status':'FAIL'}))
            package=candidate_fixture(tmp)
            p=subprocess.run([sys.executable,str(TOOLS/'mark_playable.py'),'--package',str(package),'--report',str(report)],text=True,capture_output=True)
            self.assertNotEqual(p.returncode,0)
            self.assertFalse((package/'INTEGRATION_STATUS').exists())

if __name__=='__main__': unittest.main(verbosity=2)
