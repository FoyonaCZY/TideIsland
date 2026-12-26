"""Author every original material used by the game.

This is the only entry point. Each file in Scripts/Materials owns a few related
materials and exposes build(new), where new(...) returns a small node helper.
Set TIDE_ONLY=clay,water to rebuild selected files.

Vertex contract for solid meshes (see IslandClay.h):
  Color.rgb pigment, Color.a baked ambient occlusion, UV0.x surface id, UV0.y wind weight.
"""
import glob, os, sys, traceback
import unreal as u

TOOLS = u.AssetToolsHelpers.get_asset_tools()
EDIT = u.MaterialEditingLibrary
STORE = u.EditorAssetLibrary


class Mat:
    def __init__(self, name, unlit=False, blend=None, two_sided=False, shading=None, domain=None, instanced=True, **props):
        path = '/Game/Materials/' + name
        if STORE.does_asset_exist(path):
            self.m = STORE.load_asset(path); EDIT.delete_all_material_expressions(self.m)
        else:
            self.m = TOOLS.create_asset(name, '/Game/Materials', u.Material, u.MaterialFactoryNew())
        self.name, self.x, self.y = name, -1600, 0
        put = self.m.set_editor_property
        if domain is not None: put('material_domain', domain)
        put('two_sided', two_sided)
        put('shading_model', shading or (u.MaterialShadingModel.MSM_UNLIT if unlit else u.MaterialShadingModel.MSM_DEFAULT_LIT))
        put('blend_mode', blend or u.BlendMode.BLEND_OPAQUE)
        if instanced: put('used_with_instanced_static_meshes', True)
        for k, v in props.items(): put(k, v)

    def node(self, cls, **kw):
        """cls may be a class or a name such as 'Time' for MaterialExpressionTime."""
        if isinstance(cls, str): cls = getattr(u, 'MaterialExpression' + cls)
        n = EDIT.create_material_expression(self.m, cls, self.x, self.y)
        self.y += 160
        if self.y > 1600: self.y, self.x = 0, self.x + 260
        for k, v in kw.items(): n.set_editor_property(k, v)
        return n

    def scalar(self, name, value): return self.node('ScalarParameter', parameter_name=name, default_value=float(value))
    def vector(self, name, r, g, b, a=1.0): return self.node('VectorParameter', parameter_name=name, default_value=u.LinearColor(r, g, b, a))
    def color(self): return self.node('VertexColor')
    def pos(self): return self.node('WorldPosition')
    def uv(self, index=0): return self.node('TextureCoordinate', coordinate_index=index)
    def time(self): return self.node('Time')

    def link(self, a, b, pin='', out=''):
        assert EDIT.connect_material_expressions(a, out, b, pin), (self.name, a, out, b, pin)

    def custom(self, description, inputs, code, size=3):
        """HLSL block. inputs maps a name to a node or a (node, output pin) pair."""
        slots = []
        for name in inputs:
            i = u.CustomInput(); i.set_editor_property('input_name', name); slots.append(i)
        n = self.node('Custom', inputs=slots, description=description, code=code,
                      output_type=getattr(u.CustomMaterialOutputType, 'CMOT_FLOAT%d' % size))
        for name, source in inputs.items():
            if isinstance(source, tuple): self.link(source[0], n, name, source[1])
            else: self.link(source, n, name)
        return n

    def out(self, prop, node, pin=''):
        assert EDIT.connect_material_property(node, pin, getattr(u.MaterialProperty, 'MP_' + prop)), (self.name, prop)

    def save(self):
        EDIT.layout_material_expressions(self.m); EDIT.recompile_material(self.m)
        assert STORE.save_loaded_asset(self.m, False)
        u.log('TIDE_MAT OK ' + self.name)


def main():
    here = os.path.join(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()), 'Scripts', 'Materials')
    only = [s for s in os.environ.get('TIDE_ONLY', '').replace(' ', '').split(',') if s]
    failed = []
    for path in sorted(glob.glob(os.path.join(here, '*.py'))):
        stem = os.path.splitext(os.path.basename(path))[0]
        if only and stem not in only: continue
        try:
            scope = {'u': u, '__file__': path, '__name__': 'tide_material_' + stem}
            with open(path, encoding='utf-8-sig') as f: exec(compile(f.read(), path, 'exec'), scope)
            scope['build'](Mat)
        except Exception:
            failed.append(stem); u.log_error('TIDE_MAT FAILED ' + stem + '\n' + traceback.format_exc())
    u.log('TIDE_MAT FINISHED' + (' WITH ERRORS ' + ','.join(failed) if failed else ''))


main()
