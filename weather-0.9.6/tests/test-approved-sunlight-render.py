import sys, struct, numpy as np, moderngl
oldpath,newpath=sys.argv[1:3];ctx=moderngl.create_standalone_context(backend='egl');w,h=800,600
fb=ctx.simple_framebuffer((w,h),components=4);fb.use();ctx.enable(moderngl.BLEND)
buf=ctx.buffer(struct.pack('20f',-1,1,0,0,0,-1,-1,0,0,1,1,1,0,1,0,1,-1,0,1,1))
def setup(path):
 body=open(path).read().split('R"GLSL(')[1].split(')GLSL"')[0]
 p=ctx.program(vertex_shader='#version 330\n#define V2F out\n#define VERT_IN in\n#define VERTEX\n'+body,fragment_shader='#version 330\n#define V2F in\n#define FRAG_OUT color\nout vec4 color;\n#define FRAGMENT\n'+body)
 p['u_viewProj'].write(struct.pack('16f',1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1))
 return p,ctx.vertex_array(p,[(buf,'3f 2f','a_position','a_uv')])
def result(p,v,theme,strength=1.,with_weather=False,night=0.,rain=0.,fog=0.,storm=0.):
 fb.clear(.2,.6,.2,1)
 p['u_time']=1.23
 for key,val in {'u_weatherFlash':0.,'u_weatherSeed':1.,'u_dynamicNight':night,'u_dynamicRain':rain,'u_dynamicStorm':storm,'u_dynamicFog':fog,'u_dynamicClear':1.,'u_dynamicBaseNight':0.,'u_lightStrength':strength if strength is not None else 0.}.items():
  if key in p:p[key]=val
 if with_weather:
  p['u_lightTheme']=10;ctx.blend_func=(moderngl.SRC_ALPHA,moderngl.ONE_MINUS_SRC_ALPHA);v.render(mode=moderngl.TRIANGLE_STRIP)
 if strength is not None:
  p['u_lightTheme']=theme;ctx.blend_func=(moderngl.SRC_ALPHA,moderngl.ONE);v.render(mode=moderngl.TRIANGLE_STRIP)
 return np.frombuffer(fb.read(components=3,alignment=1),np.uint8).reshape(h,w,3).copy()
old,ov=setup(oldpath);new,nv=setup(newpath)
for theme in (0,1):
 assert np.array_equal(result(old,ov,theme),result(new,nv,theme)),f'approved theme {theme} differs'
 zero=result(new,nv,theme,0);half=result(new,nv,theme,.5);full=result(new,nv,theme,1)
 assert zero.mean()<half.mean()<full.mean()
 daymask=(full.astype(int)-zero.astype(int));assert daymask.max()>50
 print('theme',theme,'approved identical; means off/half/full',*[round(x.mean(),2) for x in (zero,half,full)])
for mode in ({'rain':1.},{'fog':1.},{'storm':1.,'rain':1.}):
 actual=result(new,nv,0,0,True,**mode)
 hidden=result(new,nv,0,None,True,**mode)
 assert np.array_equal(actual,hidden)
print('PASS approved original additive look, intensity fades, and full-weather pass')
