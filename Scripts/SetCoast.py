import os
import unreal as u
# Only refresh world shaders. The two small shaders are already saved.
p=os.path.join(u.Paths.project_dir(),'Scripts','MakeMaterials.py')
code=open(p,encoding='utf-8-sig').read().replace("['M_Clay','M_Lantern','M_Silhouette']", "['M_Clay']")
exec(compile(code,p,'exec'))
