import sys, struct
sys.path.append('/usr/lib/python3/dist-packages')
import moderngl
import numpy as np
body=open(sys.argv[1]).read().split('R"GLSL(')[1].split(')GLSL"')[0]
c=moderngl.create_standalone_context(backend='egl')
p=c.program(vertex_shader='#version 330\n#define V2F out\n#define VERT_IN in\n#define VERTEX\n'+body, fragment_shader='#version 330\n#define V2F in\n#define FRAG_OUT color\nout vec4 color;\n#define FRAGMENT\n'+body)
v=c.buffer(struct.pack('20f',-1,1,0,0,0,-1,-1,0,0,1,1,1,0,1,0,1,-1,0,1,1)); vao=c.vertex_array(p,[(v,'3f 2f','a_position','a_uv')]);p['u_viewProj'].write(struct.pack('16f',1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1));p['u_time']=0
fb=c.simple_framebuffer((200,150),components=4);fb.use();c.enable(moderngl.BLEND);c.blend_func=moderngl.SRC_ALPHA,moderngl.ONE
for theme in range(8):
 fb.clear(0,0,0,1);p['u_lightTheme']=theme;vao.render(mode=moderngl.TRIANGLE_STRIP)
 a=np.frombuffer(fb.read(components=3),dtype=np.uint8).reshape(-1,3).sum(axis=0); print('theme',theme, 'RGB sum',*a);assert a.sum()>0
 if theme in (0,4,7): assert a[0]>a[2]
 else: assert a[2]>a[0]
print('PASS: eight warm/cool shader themes render on',c.info['GL_RENDERER'])
