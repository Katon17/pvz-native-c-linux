from pathlib import Path
import sys
s=(Path(sys.argv[1])/'src/Lawn/Widget/NewOptionsDialog.cpp').read_text();h=(Path(sys.argv[1])/'src/Lawn/Widget/NewOptionsDialog.h').read_text()
assert 'kSelectorLinkY = 309' in h
assert 'mBackToMainButton->Resize(107, 330, 209, 25)' in s
assert 'this, "[MAIN_MENU_BUTTON]", true)' in s
for name,x,w in [('Skin',110,64),('About',175,72),('Cheat',248,70)]:
 assert f'm{name}LinkRect = Sexy::Rect({x}, kSelectorLinkY - 12, {w}, 20)' in s
for item in ['mBackToMainButton->SetLabel("[CREDITS]")','mApp->ShowAwardScreen(AwardType::AWARD_CREDITS_ZOMBIENOTE, false)']:
 assert item in s
boxes=[(110,297,64,20),(175,297,72,20),(248,297,70,20),(107,330,209,25),(284,250,46,45),(30,381,330,100)]
for i,a in enumerate(boxes):
 for b in boxes[i+1:]: assert not (a[0]<b[0]+b[2] and b[0]<a[0]+a[2] and a[1]<b[1]+b[3] and b[1]<a[1]+a[3]),(a,b)
print('PASS geometry: selector links, Credits, checkbox, footer do not intersect; Credits action preserved')
print('Static geometry only; no real rendered font, clicks or gameplay tested')
