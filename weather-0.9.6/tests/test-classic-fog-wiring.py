from pathlib import Path
import sys
root=Path(sys.argv[1])/'src';b=(root/'Lawn/Board.cpp').read_text();s=(root/'SexyAppFramework/graphics/SunlightShader.h').read_text();h=(root/'Lawn/DynamicWeatherState.h').read_text()
assert 'IMAGE_FOG : Sexy::IMAGE_FOG_SOFTWARE' in b
assert 'gDynamicFog.Reveal(plant->mPlantCol, plant->mRow, 4, offsetCells)' in b
assert 'gDynamicFog.Reveal(plant->mPlantCol, plant->mRow, 1, offsetCells)' in b
assert 'board->ChooseSeedsOnCurrentLevel()' in b and 'HasSeedType(SeedType::SEED_PLANTERN)' in b
assert '(1.0f-gDynamicWeather.fog)*600.0f' in b
assert 'DrawDynamicClassicFog(this, g);' in b
assert 'mGridCelFog[x][y] * weatherFogVisibility' in b
assert 'phase!=DAY || nativeStorm' in h and '(phase==DAY && !nativeStorm)' in h
assert 'float mist = fog *' not in s
print('PASS source wiring classic sprite, right-to-left slide, Plantern & Torchwood, unlock guard, native fog & no full-screen wash')
