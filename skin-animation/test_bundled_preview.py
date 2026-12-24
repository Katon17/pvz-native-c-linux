#!/usr/bin/env python3
"""Bundled-launcher filesystem tests with fake engine; not a gameplay test."""
import os, subprocess, tempfile, shutil
from pathlib import Path
src=Path(__file__).with_name('pvz-skin-bundled-preview')
with tempfile.TemporaryDirectory() as tmp:
 root=Path(tmp); bindir=root/'opt/bin'; bindir.mkdir(parents=True)
 launcher=bindir/'pvz-skin-animation-preview'; shutil.copy(src,launcher); launcher.chmod(0o755)
 native=bindir/'pvz-native'; native.write_text('#!/bin/sh\nprintf launched > "$TEST_LOG"\n'); native.chmod(0o755)
 engine=root/'opt/lib/pvz-native/engine/pvz-portable'; engine.parent.mkdir(parents=True); engine.write_text('#!/bin/sh\n'); engine.chmod(0o755)
 bundle=root/'opt/share/skin-pvz2/reanim'; bundle.mkdir(parents=True); (bundle/'test.reanim').write_text('bundled')
 zenity=bindir/'zenity'; zenity.write_text('#!/bin/sh\nexit 0\n'); zenity.chmod(0o755)
 data=root/'data'; original=data/'pvz-native'; (original/'assets').mkdir(parents=True); (original/'assets/main.pak').write_text('original'); (original/'saves').mkdir(); (original/'saves/progress').write_text('save')
 env=dict(os.environ, HOME=str(root),XDG_DATA_HOME=str(data),PATH=str(bindir)+':'+os.environ['PATH'],TEST_LOG=str(root/'log'))
 dest=data/'pvz-native-skin-animation-preview/xdg-data/pvz-native/skins/pvz2'; launch=lambda: subprocess.run([str(launcher)],env=env,capture_output=True)
 assert launch().returncode==0; assert (dest/'reanim/test.reanim').read_text()=='bundled'; assert (original/'assets/main.pak').read_text()=='original'
 (dest/'reanim/test.reanim').write_text('existing'); assert launch().returncode==0; assert (dest/'reanim/test.reanim').read_text()=='existing'; assert (original/'saves/progress').read_text()=='save'
 shutil.rmtree(dest); shutil.rmtree(bundle.parent); (root/'log').unlink(); assert launch().returncode!=0; assert not dest.exists() and not (root/'log').exists()
 print('PASS bundled first launch, existing skin retained, original data untouched, missing bundle fails safely')
