"""Rooms without a roof, see IslandInside.cpp. Both wear the clay of M_Clay.

M_Cutaway  can dissolve: roofs that lift off and neighbours that stand in the view. Fade 0 is solid, 1 is gone. What lies lower
           than Low (world height) never fades, so a neighbour keeps its pavement. The engine turns the opacity into a fine grain
           that the anti-aliasing smooths out, so nothing has to be sorted.
M_Indoor   what stands under the roof: it stays dry in the rain, and Fill is the light that a room keeps between its walls.
"""
import os, sys
_scripts = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.append(_scripts); sys.path.append(os.path.join(_scripts, 'Materials'))
import Shade
import clay


def clay_of(m, surface):
    pigment, pos, uv, clock = m.color(), m.node('WorldPosition', world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS), m.uv(), m.time()
    look = Shade.block(m, 'What the surface is made of', {
        'Pig': pigment, 'Ao': (pigment, 'A'), 'P': pos, 'UV': uv, 'N': m.node('VertexNormalWS'), 'Tan': m.node('VertexTangentWS'), 'Eye': m.node('CameraVectorWS'), 'Grit': m.scalar('Grit', 1.), 'Power': m.scalar('Power', 1.), 'Clock': clock,
        **Shade.moods(m, 'Key', 'KeyDir', 'Top', 'Side', 'Under', 'Haze', 'Zenith', 'Cloud', 'Air')},
        surface, 3, {'Rough': 1, 'Metal': 1, 'Spec': 1, 'Open': 1, 'Nrm': 3, 'Lit': 3})
    m.out('BASE_COLOR', look, 'return')
    m.out('ROUGHNESS', look, 'Rough')
    m.out('METALLIC', look, 'Metal')
    m.out('SPECULAR', look, 'Spec')
    m.out('AMBIENT_OCCLUSION', look, 'Open')
    m.out('NORMAL', look, 'Nrm')
    return look, pigment, pos


def build(new):
    m = new('M_Cutaway', tangent_space_normal=False, blend=u.BlendMode.BLEND_MASKED, dither_opacity_mask=True)
    look, _, pos = clay_of(m, clay.SURFACE)
    m.out('EMISSIVE_COLOR', look, 'Lit')
    m.out('OPACITY_MASK', m.custom('Dissolve', {'P': pos, 'Fade': m.scalar('Fade', 0.), 'Low': m.scalar('Low', -100000.)},
                                   'return 1.-Fade*smoothstep(Low,Low+10.,P.z);', 1))
    m.save()

    m = new('M_Indoor', tangent_space_normal=False)
    dry = clay.SURFACE.replace('float wet=Side.a*saturate', 'float wet=0.*saturate')
    assert dry != clay.SURFACE
    look, pigment, _ = clay_of(m, dry)
    m.out('EMISSIVE_COLOR', m.custom('Light between the walls', {'Base': look, 'Lit': (look, 'Lit'), 'Ao': (pigment, 'A'), 'Fill': m.vector('Fill', .1, .1, .1, 0.)},
                                     'return Lit+Base*Fill.rgb*lerp(.35,1.,Ao);'))
    m.save()
