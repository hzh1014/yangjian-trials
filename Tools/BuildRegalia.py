"""Create the vertex-painted metal shared by the hero, polearm and hound."""
import unreal as u

folder = '/Game/YangJian/Regalia'
name = 'M_Regalia'
assets = u.EditorAssetLibrary
if not assets.does_asset_exist(folder + '/M_Undercoat'):
    coat = u.AssetToolsHelpers.get_asset_tools().create_asset('M_Undercoat', folder, u.Material, u.MaterialFactoryNew())
    coat.set_editor_property('used_with_skeletal_mesh', True)
    color = u.MaterialEditingLibrary.create_material_expression(coat, u.MaterialExpressionConstant3Vector, -340, 0)
    color.set_editor_property('constant', u.LinearColor(.017, .026, .039, 1))
    if not u.MaterialEditingLibrary.connect_material_property(color, '', u.MaterialProperty.MP_BASE_COLOR):
        raise RuntimeError('Undercoat base color')
    u.MaterialEditingLibrary.recompile_material(coat)
    if not assets.save_loaded_asset(coat):
        raise RuntimeError('Could not save undercoat')
    u.log('Undercoat saved')
if not assets.does_asset_exist(folder + '/' + name):
    mat = u.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, u.Material, u.MaterialFactoryNew())
    edit = u.MaterialEditingLibrary
    mp = u.MaterialProperty
    
    def node(kind, x, y):
        return edit.create_material_expression(mat, kind, x, y)
    
    paint = node(u.MaterialExpressionVertexColor, -930, 0)
    gain = node(u.MaterialExpressionScalarParameter, -940, 300)
    gain.set_editor_property('parameter_name', 'Radiance')
    gain.set_editor_property('default_value', 1.0)
    mask = node(u.MaterialExpressionMultiply, -690, 240)
    glow = node(u.MaterialExpressionMultiply, -440, 240)
    if not all([
        edit.connect_material_property(paint, '', mp.MP_BASE_COLOR),
        edit.connect_material_expressions(paint, 'A', mask, 'A'),
        edit.connect_material_expressions(gain, '', mask, 'B'),
        edit.connect_material_expressions(mask, '', glow, 'A'),
        edit.connect_material_expressions(paint, '', glow, 'B'),
        edit.connect_material_property(glow, '', mp.MP_EMISSIVE_COLOR)
    ]):
        raise RuntimeError('Invalid vertex paint connections')
    for i, (output, value) in enumerate([(mp.MP_METALLIC, .42), (mp.MP_ROUGHNESS, .39)]):
        scalar = node(u.MaterialExpressionConstant, -310, -300+i*140)
        scalar.set_editor_property('r', value)
        if not edit.connect_material_property(scalar, '', output):
            raise RuntimeError(str(output))
    edit.recompile_material(mat)
    if not u.EditorAssetLibrary.save_loaded_asset(mat):
        raise RuntimeError(name)
    u.log('Regalia material saved')
