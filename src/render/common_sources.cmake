# CPU-side asset preparation and typed command production shared by all ports.
# GPU implementations are selected by each platform separately.
set(OR2_COMMON_RENDER_SOURCES
    "${CMAKE_CURRENT_LIST_DIR}/native_mesh_source.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/native_material_source.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/native_model_submission.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/native_model_asset.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/native_model_parameters.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/native_sprite_geometry.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/native_sprite_submission.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/pmt_texture_source.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/texture_decode.cpp")
