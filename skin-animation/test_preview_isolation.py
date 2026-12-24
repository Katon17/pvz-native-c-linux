#!/usr/bin/env python3
"""Test experimental preview initialization with fake launcher and no game.
Only temporary files are created. It does not test the real GUI or gameplay.
"""
import fcntl
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

source=Path(sys.argv[1]) if len(sys.argv)>1 else Path(__file__).with_name('pvz-skin-animation-preview')
with tempfile.TemporaryDirectory(prefix='pvz-preview-isolation-') as tmp:
    root=Path(tmp); bin=root/'bin'; bin.mkdir()
    shutil.copy(source,bin/'pvz-skin-animation-preview'); (bin/'pvz-skin-animation-preview').chmod(0o755)
    (bin/'pvz-native').write_text('#!/bin/sh\nprintf "%s\\n%s\\n%s\\n" "$XDG_DATA_HOME" "$XDG_CONFIG_HOME" "${PVZ_ENGINE-unset}" > "$TEST_LOG"\n')
    (bin/'pvz-native').chmod(0o755)
    engine=root/'lib'/'pvz-native'/'engine'/'pvz-portable'; engine.parent.mkdir(parents=True); engine.write_text('#!/bin/sh\nexit 0\n'); engine.chmod(0o755)
    (bin/'zenity').write_text('#!/bin/sh\n[ "$1" != --question ]\n'); (bin/'zenity').chmod(0o755)
    data=root/'xdg-data'; config=root/'xdg-config'; original=data/'pvz-native'
    (original/'assets').mkdir(parents=True); (original/'saves'/'userdata').mkdir(parents=True)
    (original/'assets'/'main.pak').write_bytes(b'original asset')
    (original/'saves'/'registry.regemu').write_bytes(b'original registry')
    (original/'saves'/'userdata'/'progress').write_bytes(b'original progress')
    env=dict(os.environ,HOME=str(root),XDG_DATA_HOME=str(data),XDG_CONFIG_HOME=str(config),PATH=str(bin)+':'+os.environ['PATH'],PVZ_ENGINE='/not/a/real/engine',TEST_LOG=str(root/'game-log'))
    base=data/'pvz-native-skin-animation-preview'; p=base/'xdg-data'/'pvz-native'
    # Importer was run before preview: the parent already exists.
    (p/'skins'/'pvz2'/'reanim').mkdir(parents=True); (p/'skins'/'pvz2'/'reanim'/'skin').write_text('kept')
    def run(success):
        r=subprocess.run([str(bin/'pvz-skin-animation-preview')],env=env,stdout=subprocess.PIPE,stderr=subprocess.PIPE)
        assert (r.returncode==0)==success, (r.returncode,r.stderr.decode(errors='replace'))
    run(True)
    assert (p/'assets'/'main.pak').read_bytes()==b'original asset'
    assert (p/'saves'/'userdata'/'progress').read_bytes()==b'original progress'
    assert not (p/'saves'/'registry.regemu').exists()
    backups=list((p/'saves').glob('registry-original-copy.*'))
    assert len(backups)==1 and backups[0].read_bytes()==b'original registry'
    assert (p/'skins'/'pvz2'/'reanim'/'skin').read_text()=='kept'
    assert (original/'saves'/'registry.regemu').read_bytes()==b'original registry'
    assert (root/'game-log').read_text().splitlines()==[str(base/'xdg-data'),str(base/'xdg-config'),'unset']
    # Second invocation never overwrites independent preview progress.
    (p/'saves'/'userdata'/'progress').write_bytes(b'preview progress')
    run(True)
    assert (p/'saves'/'userdata'/'progress').read_bytes()==b'preview progress'
    assert (original/'saves'/'userdata'/'progress').read_bytes()==b'original progress'
    # Interrupted importer: backup-only state recovers before game start.
    dest=p/'skins'/'pvz2'; recovery=p/'skins'/'.skin-transaction-backup'
    dest.rename(recovery); run(True)
    assert dest.is_dir() and not recovery.exists() and (dest/'reanim'/'skin').read_text()=='kept'
    # Conflicting generations block launch and leave both intact.
    recovery.mkdir(); (recovery/'marker').write_text('preserve')
    run(False); assert dest.is_dir() and (recovery/'marker').read_text()=='preserve'
    shutil.rmtree(recovery)
    # Locked session must not execute game.
    (root/'game-log').unlink()
    with open(base/'session.lock','w') as lock:
        fcntl.flock(lock,fcntl.LOCK_EX|fcntl.LOCK_NB)
        run(False); assert not (root/'game-log').exists()
    engine.unlink(); run(False); assert not (root/'game-log').exists()
    print('PASS: pre-import initialization, original data isolation, fresh registry, no overwrite, recovery, conflict refusal, lock and missing engine refusal')
