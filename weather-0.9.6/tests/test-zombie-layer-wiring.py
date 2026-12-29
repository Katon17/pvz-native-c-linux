import sys,pathlib
r=pathlib.Path(sys.argv[1]);b=(r/'src/Lawn/Board.cpp').read_text();g=(r/'src/SexyAppFramework/graphics/GLInterface.cpp').read_text();z=(r/'src/Lawn/Zombie.cpp').read_text()
block=b[b.index('mApp->mGLInterface->BeginWeatherPlantTint', b.index('case RenderObjectType::RENDER_ITEM_TOP_UI:')):]
block=block[:block.index('mApp->mGLInterface->EndWeatherPlantTint();')]
assert 'for (int itemIndex = 0; itemIndex < aRenderItemCount; ++itemIndex)' in block
assert 'RENDER_ITEM_PLANT' in block and 'RENDER_ITEM_ZOMBIE' in block
assert 'item.mZombie->BeginDraw(&clipped)' in block and 'item.mZombie->Draw(&clipped)' in block and 'item.mZombie->EndDraw(&clipped)' in block
assert 'mSeedBank->mX' in block and 'mSeedBank->mWidth' in block
assert 'u_redrawClip' in g and 'v_scenePosition.x >= u_redrawClip.z' in g and 'v_scenePosition.y >= u_redrawClip.w' in g
assert 'g->ClearClipRect();' in z and 'GfxFlush();\n    glUniform4f(gUfPlantEffect, 0.0f' in g
print('PASS sorted plant+zombie redraw, full seed-bank hard clip, weather tint and scope reset; not a gameplay test')
