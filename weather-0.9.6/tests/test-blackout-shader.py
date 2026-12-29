# Compare plant redraw shading against the existing full-screen shader on
# an identical opaque synthetic sprite. Not a game/skin integration test.
import sys,struct,numpy as np,moderngl
main=open(sys.argv[1]).read().split('R"DELIMITER(')[1].split(')DELIMITER"')[0]
weather=open(sys.argv[2]).read().split('R"GLSL(')[1].split(')GLSL"')[0]
ctx=moderngl.create_standalone_context(backend='egl');fb=ctx.simple_framebuffer((800,600),components=4);fb.use();ctx.enable(moderngl.BLEND)
def program(src):
 return ctx.program(vertex_shader='#version 330\n#define V2F out\n#define VERT_IN in\n#define VERTEX\n'+src,fragment_shader='#version 330\n#define V2F in\n#define FRAG_OUT color\nout vec4 color;\n#define TEX2D texture\n#define FRAGMENT\n'+src)
m=program(main);w=program(weather)
if 'u_redrawClip' in m:m['u_redrawClip']=(0,0,800,600)
ortho=struct.pack('16f',2/800,0,0,0, 0,-2/600,0,0, 0,0,1,0, -1,1,0,1)
for p in (m,w):p['u_viewProj'].write(ortho)
positions=[(0,0,0,0,0),(0,600,0,0,1),(800,0,0,1,0),(800,600,0,1,1)]
color=(.2,.6,.8,1.)
vdata=[]
for x,y,z,u,v in positions:vdata += [x,y,z,*color,u,v]
v=ctx.buffer(struct.pack('%df'%len(vdata),*vdata));mva=ctx.vertex_array(m,[(v,'3f 4f 2f','a_position','a_color','a_uv')])
wdata=[v for point in positions for v in point];wv=ctx.buffer(struct.pack('%df'%len(wdata),*wdata));wva=ctx.vertex_array(w,[(wv,'3f 2f','a_position','a_uv')])
for k,v in {'u_useTexture':0,'u_clampUvEnabled':0,'u_mixedBlend':0,'u_projectedShadow':(0.,0.)}.items():
 if k in m:m[k]=v
def read():return np.frombuffer(fb.read(components=3,alignment=1),np.uint8).reshape(600,800,3).copy().astype(int)
def compare(name,night,rain,storm,cloud,dayLight,moonLight,flash=0.,blackout=0.):
 time=4.321;seed=2.;base=0.
 fb.clear(0,0,0,1);ctx.blend_func=(moderngl.SRC_ALPHA,moderngl.ONE_MINUS_SRC_ALPHA)
 m['u_plantBlackout']=blackout;m['u_plantWeather']=(night,rain,storm,cloud);m['u_plantEffect']=(1.,flash,seed,base);m['u_plantLight']=(dayLight,moonLight,0.,0.);m['u_plantClock']=(time,time)
 mva.render(mode=moderngl.TRIANGLE_STRIP);actual=read()
 fb.clear(*color);ctx.blend_func=(moderngl.SRC_ALPHA,moderngl.ONE_MINUS_SRC_ALPHA)
 values={'u_time':time,'u_lightTheme':10,'u_dynamicNight':night,'u_dynamicRain':rain,'u_dynamicStorm':storm,'u_dynamicBlackout':blackout,'u_dynamicCloud':cloud,'u_dynamicFog':0.,'u_dynamicClear':1. if (dayLight or moonLight) else 0.,'u_dynamicBaseNight':base,'u_weatherFlash':flash,'u_weatherSeed':seed,'u_lightStrength':1.}
 for k,v in values.items():
  if k in w:w[k]=v
 wva.render(mode=moderngl.TRIANGLE_STRIP)
 ctx.blend_func=(moderngl.SRC_ALPHA,moderngl.ONE)
 for theme,strength in ((0,dayLight),(1,moonLight)):
  if strength:
   # The approved sunlight quad is 565 pixels high; change its vertices to match.
   pts=[(0,0,0,0,0),(0,565,0,0,1),(800,0,0,1,0),(800,565,0,1,1)]
   wv.write(struct.pack('20f',*[v for point in pts for v in point]));w['u_lightTheme']=theme;w['u_lightStrength']=strength;wva.render(mode=moderngl.TRIANGLE_STRIP)
   wv.write(struct.pack('20f',*wdata))
 expected=read();delta=np.abs(actual-expected)
 # Small differences are expected because the reference uses multiple 8-bit
 # framebuffer passes and the plant applies them in a single shader pass.
 print(name,'MAE',round(delta.mean(),3),'p99',np.percentile(delta,99),'max',delta.max(),'brightness',round(expected.mean(),2))
 if blackout==1. and flash==0.:assert expected.mean()<3
 if blackout==1. and flash==1.:assert expected.mean()>80
 assert delta.mean()<1.8 and np.percentile(delta,99)<4
compare('clear day',0,0,0,0,1,0)
compare('clear night',1,0,0,0,0,1)
compare('cloudy',.3,0,0,1,0,0)
compare('rain',.2,1,0,0,0,0)
compare('storm+flash',.5,1,1,0,0,0,1)
compare('blackout storm',1,1,1,0,0,0,0,1)
compare('blackout flash',1,1,1,0,0,0,1,1)
compare('blackout transition',.8,1,1,0,0,0,.4,.6)
# Force the hard clip and simulate a drawable that ignored its Graphics clip.
# Only pixels inside the bank may change, even without a GL scissor.
if 'u_redrawClip' in m:
 fb.clear(0,0,0,1);ctx.blend_func=(moderngl.SRC_ALPHA,moderngl.ONE_MINUS_SRC_ALPHA)
 m['u_redrawClip']=(100,30,600,120);m['u_plantBlackout']=0.;m['u_plantWeather']=(0,0,0,0);m['u_plantLight']=(0,0,0,0);m['u_plantEffect']=(1,0,0,0)
 mva.render(mode=moderngl.TRIANGLE_STRIP);clipped=read();mask=(clipped[:,:,1]>0)
 assert mask.sum()==500*90
 assert mask[600-120:600-30,100:600].all()
 print('PASS shader-enforced bank clip on an unclipped sprite, and no drawing outside')
 m['u_redrawClip']=(0,0,800,600)
# Disabled tint must leave normal rendering unaffected.
fb.clear(0,0,0,1);ctx.blend_func=(moderngl.SRC_ALPHA,moderngl.ONE_MINUS_SRC_ALPHA);m['u_plantEffect']=(0,0,0,0);mva.render(mode=moderngl.TRIANGLE_STRIP);normal=read()
assert np.max(np.abs(normal-np.array([51,153,204])))<=1
print('PASS plant fragments match scene weather/light; normal UI rendering unaffected')
