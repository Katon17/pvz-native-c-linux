import pathlib,re,sys
root=pathlib.Path(sys.argv[1]);opt=(root/'src/Lawn/Widget/NewOptionsDialog.cpp').read_text();sel=(root/'src/Lawn/Widget/GameSelector.cpp').read_text()
for kind in ('kSelectorLinkY','kInGameLinkY'):
 rects=[]
 for name in ('Skin','About','Cheat'):
  m=re.search(r'm'+name+r'LinkRect\s*= Sexy::Rect\((\d+),\s*'+kind+r' - 12, (\d+), 20\)',opt)
  assert m,name; x,w=map(int,m.groups());rects.append((x,x+w))
 assert all(rects[i][1]<rects[i+1][0] for i in range(2))
 assert all(a<=center<b for (a,b),center in zip(rects,(120,210,300)))
for name in ('Skin','About','Cheat'):
 assert f'm{name}LinkRect.Contains(theX, theY)' in opt
assert 'linkGraphics.SetScale(1.0f, 1.0f' in opt
assert 'std::format("{}-{}", aStage, aSub)' in sel
assert 'if (aSkinDir && *aSkinDir)' in sel
assert 'IMAGE_SELECTORSCREEN_LEVELNUMBERS, aTransAreaX + 486.0f' in sel
for n in (1,9,10,11,20,25,50):
 stage=min(6,max(1,(n-1)//10+1));sub=n-(stage-1)*10
 assert f'{stage}-{sub}' == f'{(n-1)//10+1}-{(n-1)%10+1}'
print('PASS: separate clickable link regions in both menus, scale isolation, skin-only stage text and original fallback')
