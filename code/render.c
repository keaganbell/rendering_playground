
static char *texture_file_path = "../data/textures/";

static void perspective_projection(float n, float f, float aspect, float fov, Mat4 *out) {
    float theta = (float)(fov/180.0f*PI);
    float t = 1.0f/tanf(theta*0.5f);
    float x = t/aspect;
    float y = t;
    float z = f/(f - n);
    float w = 1.0;
    float u = -n*f/(f - n);
    *out = (Mat4){
        x, 0.0f, 0.0f, 0.0f,
        0.0f, y, 0.0f, 0.0f,
        0.0f, 0.0f, z,    w,
        0.0f, 0.0f, u, 0.0f
    };
}

static void camera_view(Basis basis, Vec3 p, Mat4 *out) {
    Vec3 f = basis.z;
    Vec3 r = basis.x;
    Vec3 u = basis.y;
    *out = (Mat4){
                r.x,         u.x,         f.x, 0.0f,
                r.y,         u.y,         f.y, 0.0f,
                r.z,         u.z,         f.z, 0.0f,
        -dot3(r, p), -dot3(u, p), -dot3(f, p), 1.0f
    };
}

static void initialize_view(Render_State *r) {
#if 0
    r->view_basis = (Basis){ 
        vec3(1.0f, 0.0f, 0.0f),
        vec3(0.0f, 1.0f, 0.0f),
        vec3(0.0f, 0.0f, 1.0f),
    };
    r->view_pos = vec3(0.0f, 0.0f, -8.0f);
#else
    r->view_basis = (Basis){ 
        vec3(-0.291223f, 0.000000f, 0.956660f),
        vec3(-0.326511f, 0.939967f, -0.099395f),
        vec3(-0.899220f, -0.341304f, -0.273738f),
    };
    r->view_pos = vec3(9.257577f, 7.984377f, 2.039345f);
#endif
}

static void update_view(Render_State *r) {

    float dt = frametime();

    if (mouse_dragging()) {
        Vec3 up_axis = vec3(0.0f, 1.0f, 0.0f);
        float look_speed = 0.3f;
        Vec2 dir = drag_direction();
        Quaternion yaw = quat(dir.x*look_speed*dt, up_axis);
        r->view_basis.x = rotate(yaw, r->view_basis.x);
        r->view_basis.z = rotate(yaw, r->view_basis.z);
        Quaternion pitch = quat(dir.y*look_speed*dt, r->view_basis.x);
        r->view_basis.z = rotate(pitch, r->view_basis.z);
        r->view_basis.y = cross(r->view_basis.z, r->view_basis.x);
    }

    Vec3 input_dir = (Vec3){0};

    const Uint8 *keys = SDL_GetKeyboardState(NULL);

    if (keys[SDL_SCANCODE_A]) {
        input_dir.x -= 1.0f;
    }
    if (keys[SDL_SCANCODE_D]) {
        input_dir.x += 1.0f;
    }

    if (keys[SDL_SCANCODE_SPACE]) {
        input_dir.y += 1.0f;
    }
    if (keys[SDL_SCANCODE_LSHIFT]) {
        input_dir.y -= 1.0f;
    }

    if (keys[SDL_SCANCODE_W]) {
        input_dir.z -= 1.0f;
    }
    if (keys[SDL_SCANCODE_S]) {
        input_dir.z += 1.0f;
    }

    if (keys[SDL_SCANCODE_P]) {
        printf("    r->view_basis = (Basis){\n");
        printf("        vec3(%ff, %ff, %ff),\n", r->view_basis.x.x, r->view_basis.x.y, r->view_basis.x.z);
        printf("        vec3(%ff, %ff, %ff),\n", r->view_basis.y.x, r->view_basis.y.y, r->view_basis.y.z);
        printf("        vec3(%ff, %ff, %ff),\n", r->view_basis.z.x, r->view_basis.z.y, r->view_basis.z.z);
        printf("    };\n");
        printf("    r->view_pos = vec3(%ff, %ff, %ff);\n", r->view_pos.x, r->view_pos.y, r->view_pos.z);
    }

    float drag_factor = -20.0f;
    float accel_factor = 120.0f;

    float speed = MIN(length3(r->view_velocity), 300.0f);

    Vec3 norm_input = norm3(input_dir);
    float accel_x = norm_input.x*r->view_basis.x.x + norm_input.z*r->view_basis.x.z;
    float accel_y = norm_input.y;
    float accel_z = -norm_input.x*r->view_basis.z.x - norm_input.z*r->view_basis.z.z;

    Vec3 acceleration = add3(scale3(vec3(accel_x, accel_y, accel_z), accel_factor), scale3(r->view_velocity, drag_factor));
    r->view_velocity = add3(scale3(acceleration, dt), r->view_velocity);
    Vec3 dv = norm3(r->view_velocity);
    r->view_pos = add3(scale3(dv, dt*speed), r->view_pos);
}

static Render_Object_ID alloc_object(Render_State *r, Render_Object_Type type) {
    Render_Object_ID result = NULL_RENDER_OBJECT;

    for (int i = 1; i < MAX_RENDER_OBJECTS; i += 1) {
        if (r->objects[i].type == Render_Object_Type_None) {
            result = i;
            r->object_count += 1;
            break;
        }
    }

    if (result) {
        r->objects[result].type = type;
    }

    return result;
}

static void upload_buffer(SDL_GPUDevice *device, SDL_GPUBuffer *to, int to_offset, SDL_GPUTransferBuffer *from, int from_offset, uint32_t size) {
    SDL_GPUCommandBuffer *copy_cmd = SDL_AcquireGPUCommandBuffer(device);
    SDL_GPUCopyPass *copy_pass = SDL_BeginGPUCopyPass(copy_cmd);
    
    SDL_GPUTransferBufferLocation loc = {
        .transfer_buffer = from,
        .offset = from_offset,
    };
    
    SDL_GPUBufferRegion region = {
        .buffer = to,
        .size = size,
        .offset = to_offset,
    };
    
    SDL_UploadToGPUBuffer(copy_pass, &loc, &region, true);
    
    SDL_EndGPUCopyPass(copy_pass);
    SDL_SubmitGPUCommandBuffer(copy_cmd);
}

static SDL_GPUTexture *upload_bitmap(SDL_GPUDevice *device, Bitmap *bmp) {
    uint32_t mip_levels = (Uint32)SDL_floor(log2f((float)SDL_max(bmp->width, bmp->height))) + 1;

    SDL_GPUTextureCreateInfo tex_info = {
        .type = SDL_GPU_TEXTURETYPE_2D,
        .format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
        .usage = SDL_GPU_TEXTUREUSAGE_SAMPLER | SDL_GPU_TEXTUREUSAGE_COLOR_TARGET,
        .width = bmp->width,
        .height = bmp->height,
        .layer_count_or_depth = 1,
        .num_levels = mip_levels,
    };
    SDL_GPUTexture *result = SDL_CreateGPUTexture(device, &tex_info);
    assert(result);

    uint32_t size = bmp->pitch*bmp->height;
    SDL_GPUTransferBufferCreateInfo info = {
        .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
        .size = size,
    };

    SDL_GPUTransferBuffer *transfer = SDL_CreateGPUTransferBuffer(device, &info);
    void* mapped = SDL_MapGPUTransferBuffer(device, transfer, false);
    memcpy(mapped, bmp->pixels, size);
    SDL_UnmapGPUTransferBuffer(device, transfer);

    SDL_GPUCommandBuffer *cmd = SDL_AcquireGPUCommandBuffer(device);
    SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(cmd);

    SDL_UploadToGPUTexture(
        copy,
        &(SDL_GPUTextureTransferInfo){
            .transfer_buffer = transfer,
            .offset = 0
        },
        &(SDL_GPUTextureRegion){
            .texture = result,
            .w = bmp->width,
            .h = bmp->height,
            .d = 1
        },
        false
    );

    SDL_EndGPUCopyPass(copy);

    SDL_GenerateMipmapsForGPUTexture(cmd, result);
    
    SDL_SubmitGPUCommandBuffer(cmd);

    SDL_ReleaseGPUTransferBuffer(device, transfer);

    return result;
}

static Texture_Upload_Work_ID assets_work_push(Assets *assets, Texture_Slot_ID id) {
    Texture_Upload_Work_ID result = 0;
    for (int work_idx = 1; work_idx < MAX_TEXTURE_UPLOAD_WORK; work_idx += 1) {
        if (assets->work[work_idx].id == 0) {
            result = work_idx;
            assets->work[work_idx].id = id;
            assets->work[work_idx].next = 0;

            if (!assets->last_work) {
                assets->last_work = result;
            } else {
                assets->work[assets->last_work].next = result;
                assets->last_work = result;
            }

            if (!assets->first_work) {
                assets->first_work = result;
            }

            assets->work_count += 1;
            break;
        }
    }
    return result;
}

static Texture_Upload_Work_ID assets_work_pop(Assets *assets) {
    Texture_Upload_Work_ID result = 0;
    if (assets->first_work) {
        result = assets->first_work;
        assets->first_work = assets->work[result].next;
    }
    return result;
}

static uint8_t *assets_get_data(Assets *assets, int thread_index, char *filename, int *w, int *h) {
    uint8_t *result = 0;
    uint64_t hash = compute_hash_from_string(filename);
    for (int asset_idx = 0; asset_idx < assets->entry_count; asset_idx += 1) {
        Pack_Entry *e = &assets->entries[asset_idx];
        if (e->hash == hash) {
            if (e->mip_level == assets->min_mip_level) {
                void *data = SDL_malloc(e->size);
                assert(SDL_SeekIO(assets->streams[thread_index], e->offset, SDL_IO_SEEK_SET) >= 0);
                assert(SDL_ReadIO(assets->streams[thread_index], data, e->size) == e->size);
                result = data;
                *w = e->width;
                *h = e->height;
                break;
            }
        }
    }
    return result;
}

static void assets_data_free(void *ptr) {
    SDL_free(ptr);
}

static Texture_Slot_ID get_texture_slot(Render_State *r, char *uri) {
    if (!uri) return 0;

    Assets *assets = &r->assets;
    Texture_Slot_ID result = 0;

    uint64_t hash_value = compute_hash_from_string(uri);
    Texture_Slot_ID slot_id = hash_value & (MAX_TEXTURE_SLOTS - 1);
    Texture_Slot *slot = &r->textures.slots[slot_id];

    SDL_LockMutex(r->textures.mutex);

    if (!slot->uri || (strcmp(slot->uri, uri) == 0)) {

        switch (slot->state) {

            case Texture_Slot_State_Unloaded: {
                slot->uri = uri;
                slot->state = Texture_Slot_State_Load_In_Progress;
                SDL_LockMutex(assets->upload_mutex);
                Texture_Upload_Work_ID work_id = assets_work_push(assets, slot_id);
                if (work_id) {
                    SDL_SignalCondition(assets->upload_cv);
                } else {
                    printf("ERROR: Failed to allocate texture upload work.\n");
                }
                SDL_UnlockMutex(assets->upload_mutex);
            } break;

            case Texture_Slot_State_Load_In_Progress: {
                // do nothing?
            } break;

            case Texture_Slot_State_Loaded: {
                result = slot_id;
            } break;
        }

    } else {
        // ERROR: not yet handling hash collisions.
        printf("ERROR: Hash collision. %s != %s\n", slot->uri, uri);
    }

    SDL_UnlockMutex(r->textures.mutex);

    return result;
}

static SDL_GPUTexture *get_texture(Render_State *r, int obj_idx, Texture_Type type) {
    SDL_GPUTexture *result = r->blank_texture;
    Render_Object *obj = &r->objects[obj_idx];

    switch (type) {
        case Texture_Type_Albedo: {
            Texture_Slot_ID slot = get_texture_slot(r, obj->albedo_texture_uri);
            if (slot) {
                result = r->textures.slots[slot].gpu_handle;
            }
        } break;

        case Texture_Type_Normal: {
            Texture_Slot_ID slot = get_texture_slot(r, obj->normal_texture_uri);
            if (slot) {
                result = r->textures.slots[slot].gpu_handle;
            }
        } break;
    }

    return result;
}

static void render_objects(Render_State *r, SDL_GPUCommandBuffer *cmd_buf, SDL_GPUGraphicsPipeline *pipeline, SDL_GPUTexture *render_target, int width, int height) {

    Mat4 view_matrix;
    camera_view(r->view_basis, r->view_pos, &view_matrix);
    perspective_projection(0.1f, 100.0f, (float)width/height, 60.0f, &r->basic_vert_uniform.projection);

    SDL_GPUColorTargetInfo color_target_info = {
        .clear_color = {0.1f, 0.1f, 0.1f, 1.0f},
        .load_op = SDL_GPU_LOADOP_CLEAR,
        .store_op = SDL_GPU_STOREOP_RESOLVE,
        .texture = r->msaa_color_texture,
        .resolve_texture = render_target,
    };

    SDL_GPUDepthStencilTargetInfo depth_target_info = {
        .texture = r->depth_texture,
        .clear_depth = 1.0f,
        .load_op = SDL_GPU_LOADOP_CLEAR,
        .store_op = SDL_GPU_STOREOP_STORE,
        .stencil_load_op = SDL_GPU_LOADOP_DONT_CARE,
        .stencil_store_op = SDL_GPU_STOREOP_DONT_CARE,
    };

    SDL_GPURenderPass *render_pass = SDL_BeginGPURenderPass(cmd_buf, &color_target_info, 1, &depth_target_info);

    for (int obj_idx = 1; obj_idx < r->object_count; obj_idx += 1) {
        Render_Object *obj = &r->objects[obj_idx];

        SDL_BindGPUGraphicsPipeline(render_pass, pipeline);

        if (obj->type == Render_Object_Type_Object) {

            SDL_GPUBufferBinding vert_buf_bindings[] = {
                { .buffer = r->vertex_buffer, .offset = 0 },
            };
            SDL_BindGPUVertexBuffers(render_pass, 0, vert_buf_bindings, 1);

            SDL_GPUBufferBinding ind_buf_bindings[] = {
                { .buffer = r->index_buffer, .offset = 0 },
            };
            SDL_BindGPUIndexBuffer(render_pass, ind_buf_bindings, SDL_GPU_INDEXELEMENTSIZE_32BIT);

            SDL_GPUTexture *albedo_tex = get_texture(r, obj_idx, Texture_Type_Albedo);
            SDL_GPUTexture *normal_tex = get_texture(r, obj_idx, Texture_Type_Normal);

            SDL_GPUTextureSamplerBinding bindings[] = {
                {
                    .texture = albedo_tex,
                    .sampler = r->sampler,
                }, {
                    .texture = normal_tex,
                    .sampler = r->sampler,
                }
            };
        
            SDL_BindGPUFragmentSamplers(render_pass, 0, bindings, arrcount(bindings));

#if 0
            Vec3 center = add3(obj->bounds_min, scale3(obj->bounds_max, 0.5f));
            Mat4 translation = translate(center);

            obj->orientation = quat_mul_quat(r->qyaw, quat_mul_quat(r->qpitch, obj->orientation));
            obj->orientation = quat_normalize(obj->orientation);

            Basis local_basis = {
                rotate(obj->orientation, vec3(1.0f, 0.0f, 0.0f)),
                rotate(obj->orientation, vec3(0.0f, 1.0f, 0.0f)),
                rotate(obj->orientation, vec3(0.0f, 0.0f, 1.0f))
            };
            Mat4 rotation = basis_transform(local_basis);
            Mat4 model_local = mat4_mul_mat4(&rotation, &translation);
            r->basic_vert_uniform.model_view = mat4_mul_mat4(&view_matrix, &model_local);
#else
            r->basic_vert_uniform.model_view = mat4_mul_mat4(&view_matrix, &obj->world_transform);
#endif
            SDL_PushGPUVertexUniformData(cmd_buf, 0, &r->basic_vert_uniform, sizeof(Basic_Vertex_Uniform_Buffer));

            r->basic_frag_uniform.normal_scale = obj->normal_scale;
            SDL_PushGPUFragmentUniformData(cmd_buf, 0, &r->basic_frag_uniform, sizeof(Basic_Pixel_Uniform_Buffer));

            SDL_DrawGPUIndexedPrimitives(render_pass, obj->index_count, 1, obj->first_index, obj->vertex_offset, 0);
        }
    }

    SDL_EndGPURenderPass(render_pass);
}

static void *unpack_attribute(Arena *arena, cgltf_attribute *attrs, cgltf_size attr_count, cgltf_attribute_type type, cgltf_size *count_out) {
    void *result = NULL;
    cgltf_size value_count = 0;
    for (int attr_idx = 0; attr_idx < attr_count; attr_idx += 1) {
        if (attrs[attr_idx].type == type) {
            cgltf_accessor *accessor = attrs[attr_idx].data;
            *count_out = cgltf_accessor_unpack_floats(accessor, NULL, 0);
            cgltf_size size = cgltf_calc_size(accessor->type, accessor->component_type);
            result = arena_push(arena, size*(*count_out), cgltf_component_size(accessor->component_type), false);
            cgltf_accessor_unpack_floats(accessor, result, *count_out);
            break;
        }
    }
    return result;
}

static void process_mesh_data(Render_State *r, cgltf_node *node, Vertex *vertices, int vertex_capacity, uint32_t *indices, int index_capacity) {
    Mat4 local_xform, world_xform;
    cgltf_node_transform_local(node, local_xform.v);
    cgltf_node_transform_world(node, world_xform.v);

    cgltf_mesh *mesh = node->mesh;
    char *decal = "decal";
    char *name = mesh->name;
    bool is_decal = true;
    while (decal[0]) {
        if (*name++ != *decal++) {
            is_decal = false;
            break;
        }
    }

    for (int prim_idx = 0; prim_idx < mesh->primitives_count; prim_idx += 1) {

        cgltf_primitive *primitive = &mesh->primitives[prim_idx];
        int index_count = (int)primitive->indices->count;
        assert(r->index_count + index_count < index_capacity);

        Render_Object_ID objid = alloc_object(r, is_decal ? Render_Object_Type_Decal : Render_Object_Type_Object);
        assert(objid);
        Render_Object *obj = &r->objects[objid];
        obj->first_index = r->index_count;
        obj->index_count = index_count;
        obj->vertex_offset = r->vertex_count;
        obj->bounds_min = (Vec3){+FLT_MAX, +FLT_MAX, +FLT_MAX};
        obj->bounds_max = (Vec3){-FLT_MAX, -FLT_MAX, -FLT_MAX};
        obj->orientation = QUAT_IDENTITY;
        memcpy(obj->local_transform.v, local_xform.v, sizeof(Mat4));
        memcpy(obj->world_transform.v, world_xform.v, sizeof(Mat4));

        assert(cgltf_accessor_unpack_indices(primitive->indices, indices + r->index_count, sizeof(uint32_t), index_count));
        r->index_count += index_count;

        Temp_Arena scratch = begin_temp(&r->scratch_arena);

        cgltf_attribute *attrs = primitive->attributes;

        cgltf_size pos_count = 0;
        float *positions = unpack_attribute(scratch.arena, attrs, primitive->attributes_count, cgltf_attribute_type_position, &pos_count);
        assert(positions);

        cgltf_size normal_count = 0;
        float *normals = unpack_attribute(scratch.arena, attrs, primitive->attributes_count, cgltf_attribute_type_normal, &normal_count);
        assert(normals);

        cgltf_size tangent_count = 0;
        float *tangents = unpack_attribute(scratch.arena, attrs, primitive->attributes_count, cgltf_attribute_type_tangent, &tangent_count);
        assert(tangents);

        cgltf_size color_count = 0;
        float *colors = unpack_attribute(scratch.arena, attrs, primitive->attributes_count, cgltf_attribute_type_color, &color_count);

        cgltf_size uvs0_count = 0;
        float *uvs0 = unpack_attribute(scratch.arena, attrs, primitive->attributes_count, cgltf_attribute_type_texcoord, &uvs0_count);

        cgltf_material *mat = primitive->material;
        if (mat) {

            cgltf_texture *albedo_tex = mat->pbr_metallic_roughness.base_color_texture.texture;
            if (albedo_tex) {
                char *filename = albedo_tex->name;
                if (filename) {
                    char path[256];
                    snprintf(path, sizeof(path), "%s%s", texture_file_path, filename);
                    obj->albedo_texture_uri = (char *)SDL_malloc(strlen(path) + 1);
                    strcpy(obj->albedo_texture_uri, path);
                }
            }

            cgltf_texture *normal_tex = mat->normal_texture.texture;
            if (normal_tex) {
                const char *filename = normal_tex->name;
                if (filename) {
                    char path[256];
                    snprintf(path, sizeof(path), "%s%s", texture_file_path, filename);
                    obj->normal_texture_uri = (char *)SDL_malloc(strlen(path) + 1);
                    strcpy(obj->normal_texture_uri, path);
                    obj->normal_scale = mat->normal_texture.scale;
                }
            }
        }


        int vertex_count = (int)pos_count/3;
        assert(r->vertex_count + vertex_count < vertex_capacity);

        int pos_idx = 0;
        int norm_idx = 0;
        int tan_idx = 0;
        int color_idx = 0;
        int uv0_idx = 0;
        for (int vert_idx = 0; vert_idx < vertex_count; vert_idx += 1) {
            vertices[r->vertex_count + vert_idx].position.x = positions[pos_idx++];
            vertices[r->vertex_count + vert_idx].position.y = positions[pos_idx++];
            vertices[r->vertex_count + vert_idx].position.z = positions[pos_idx++];
            obj->bounds_min.x = fminf(obj->bounds_min.x, vertices[vert_idx].position.x);
            obj->bounds_min.y = fminf(obj->bounds_min.y, vertices[vert_idx].position.y);
            obj->bounds_min.z = fminf(obj->bounds_min.z, vertices[vert_idx].position.z);
            obj->bounds_max.x = fmaxf(obj->bounds_max.x, vertices[vert_idx].position.x);
            obj->bounds_max.y = fmaxf(obj->bounds_max.y, vertices[vert_idx].position.y);
            obj->bounds_max.z = fmaxf(obj->bounds_max.z, vertices[vert_idx].position.z);

            vertices[r->vertex_count + vert_idx].normal.x = normals[norm_idx++];
            vertices[r->vertex_count + vert_idx].normal.y = normals[norm_idx++];
            vertices[r->vertex_count + vert_idx].normal.z = normals[norm_idx++];

            vertices[r->vertex_count + vert_idx].tangent.x = tangents[tan_idx++];
            vertices[r->vertex_count + vert_idx].tangent.y = tangents[tan_idx++];
            vertices[r->vertex_count + vert_idx].tangent.z = tangents[tan_idx++];
            vertices[r->vertex_count + vert_idx].tangent.w = tangents[tan_idx++];

            if (colors) {
                vertices[r->vertex_count + vert_idx].color.x = colors[color_idx++];
                vertices[r->vertex_count + vert_idx].color.y = colors[color_idx++];
                vertices[r->vertex_count + vert_idx].color.z = colors[color_idx++];
            } else {
                vertices[r->vertex_count + vert_idx].color.x = 1.0f;
                vertices[r->vertex_count + vert_idx].color.y = 1.0f;
                vertices[r->vertex_count + vert_idx].color.z = 1.0f;
            }

            if (uvs0) {
                vertices[r->vertex_count + vert_idx].texcoord0.x = uvs0[uv0_idx++];
                vertices[r->vertex_count + vert_idx].texcoord0.y = uvs0[uv0_idx++];
            }
        }

        r->vertex_count += vertex_count;

        end_temp(&scratch);
    }
}

static void process_node(Render_State *r, cgltf_node *node, Vertex *vertices, int vert_cap, uint32_t *indices, int index_cap) {
    if (node->mesh) {
        process_mesh_data(r, node, vertices, vert_cap, indices, index_cap);
    }

    for (int child_idx = 0; child_idx < node->children_count; child_idx += 1) {
        cgltf_node *child = node->children[child_idx];
        process_node(r, child, vertices, vert_cap, indices, index_cap);
    }
}

static void load_scene(Render_State *r, Vertex *vertices, int vert_cap, uint32_t *indices, int index_cap) {
    cgltf_options options = {0};
    cgltf_data* data = NULL;
    cgltf_result result = cgltf_parse_file(&options, "NewSponza_Main_glTF_003.gltf", &data);

    if (result == cgltf_result_success) {

        result = cgltf_load_buffers(&options, data, "NewSponza_Main_glTF_003.gltf");
        if (result == cgltf_result_success) {
            cgltf_scene *scene = data->scene;

            for (int node_idx = 0; node_idx < scene->nodes_count; node_idx += 1) {
                cgltf_node *node = scene->nodes[node_idx];

                process_node(r, node, vertices, vert_cap, indices, index_cap);
            }

        }

    	cgltf_free(data);
    }
}

static void create_pipeline(Render_State *r, SDL_Window *window) {

    size_t vert_src_size;
    void *vert_shader_src = SDL_LoadFile("basic_vertex.spv", &vert_src_size);
    
    SDL_GPUShaderCreateInfo vert_info = {
        .code = (uint8_t *)vert_shader_src,
        .code_size = vert_src_size,
        .entrypoint = "main",
        .format = SDL_GPU_SHADERFORMAT_SPIRV,
        .stage = SDL_GPU_SHADERSTAGE_VERTEX,
        .num_samplers = 0,
        .num_storage_buffers = 0,
        .num_storage_textures = 0,
        .num_uniform_buffers = 1,
    };
    SDL_GPUShader *vert_shader = SDL_CreateGPUShader(r->device, &vert_info);
    
    SDL_free(vert_shader_src);

    size_t frag_src_size;
    void *frag_shader_src = SDL_LoadFile("basic_fragment.spv", &frag_src_size);
    
    SDL_GPUShaderCreateInfo frag_info = {
        .code = (uint8_t *)frag_shader_src,
        .code_size = frag_src_size,
        .entrypoint = "main",
        .format = SDL_GPU_SHADERFORMAT_SPIRV,
        .stage = SDL_GPU_SHADERSTAGE_FRAGMENT,
        .num_samplers = 2,
        .num_storage_buffers = 0,
        .num_storage_textures = 0,
        .num_uniform_buffers = 1,
    };
    SDL_GPUShader *frag_shader = SDL_CreateGPUShader(r->device, &frag_info);
    
    SDL_free(frag_shader_src);

    SDL_GPUVertexBufferDescription vert_buf_desc = {
        .slot = 0,
        .input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX,
        .instance_step_rate = 0,
        .pitch = sizeof(Vertex),
    };
    
    SDL_GPUVertexAttribute vert_attrs[] = {
        {
            .buffer_slot = 0,
            .location = 0,
            .format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3,
            .offset = offsetof(Vertex, position),
        }, {
            .buffer_slot = 0,
            .location = 1,
            .format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3,
            .offset = offsetof(Vertex, normal),
        }, {
            .buffer_slot = 0,
            .location = 2,
            .format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4,
            .offset = offsetof(Vertex, tangent),
        }, {
            .buffer_slot = 0,
            .location = 3,
            .format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3,
            .offset = offsetof(Vertex, color),
        }, {
            .buffer_slot = 0,
            .location = 4,
            .format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2,
            .offset = offsetof(Vertex, texcoord0),
        }, {
            .buffer_slot = 0,
            .location = 5,
            .format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2,
            .offset = offsetof(Vertex, texcoord1),
        }
    };

    SDL_GPUColorTargetDescription col_target_desc[] = {
        {
            .blend_state = {
                .enable_blend = true,
                .color_blend_op = SDL_GPU_BLENDOP_ADD,
                .alpha_blend_op = SDL_GPU_BLENDOP_ADD,
                .src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA,
                .dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
                .src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA,
                .dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
            },
            .format = SDL_GetGPUSwapchainTextureFormat(r->device, window),
        },
    };

    SDL_GPUGraphicsPipelineCreateInfo pipeline_info = {
        .vertex_shader = vert_shader,
        .fragment_shader = frag_shader,
        .primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST,
        .vertex_input_state = {
            .num_vertex_buffers = 1,
            .vertex_buffer_descriptions = &vert_buf_desc,
            .num_vertex_attributes = arrcount(vert_attrs),
            .vertex_attributes = vert_attrs,
        },
        .rasterizer_state = {
            .fill_mode = SDL_GPU_FILLMODE_FILL,
            .cull_mode = SDL_GPU_CULLMODE_NONE,
            .front_face = SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE,
        },
        .depth_stencil_state = {
            .enable_depth_test = true,
            .enable_depth_write = true,
            .compare_op = SDL_GPU_COMPAREOP_LESS,
        },
        .multisample_state = {
            .sample_count = SDL_GPU_SAMPLECOUNT_4,
        },
        .target_info = {
            .num_color_targets = 1,
            .color_target_descriptions = col_target_desc,
            .depth_stencil_format = SDL_GPU_TEXTUREFORMAT_D24_UNORM_S8_UINT,
            .has_depth_stencil_target = true,
        },
    };
    
    r->pipeline = SDL_CreateGPUGraphicsPipeline(r->device, &pipeline_info);
    if (!r->pipeline) abort();
    
    SDL_ReleaseGPUShader(r->device, frag_shader);
    SDL_ReleaseGPUShader(r->device, vert_shader);

    uint32_t target_width = 1920;
    uint32_t target_height = 1080;

    r->depth_texture = SDL_CreateGPUTexture(r->device, 
        &(SDL_GPUTextureCreateInfo) {
            .type = SDL_GPU_TEXTURETYPE_2D,
            .format = SDL_GPU_TEXTUREFORMAT_D24_UNORM_S8_UINT,
            .usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET,
            .width = target_width,
            .height = target_height,
            .layer_count_or_depth = 1,
            .num_levels = 1,
            .sample_count = SDL_GPU_SAMPLECOUNT_4
        }
    );

    r->msaa_color_texture = SDL_CreateGPUTexture(r->device, 
        &(SDL_GPUTextureCreateInfo) {
            .type = SDL_GPU_TEXTURETYPE_2D,
            .format = SDL_GetGPUSwapchainTextureFormat(r->device, window),
            .usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET,
            .width = target_width,
            .height = target_height,
            .layer_count_or_depth = 1,
            .num_levels = 1,
            .sample_count = SDL_GPU_SAMPLECOUNT_4
        }
    );
}

int SDLCALL worker_thread_entry_point(void *data) {
    Thread_Context *ctx = (Thread_Context *)data;
    int thread_index = ctx->thread_index;
    Arena *arena = ctx->arena;
    Assets *assets = &ctx->r->assets;
    Texture_Cache *textures = &ctx->r->textures;
    SDL_GPUDevice *device = ctx->r->device;

    for (;;) {
        SDL_LockMutex(assets->upload_mutex);
        Texture_Upload_Work_ID work_id = assets_work_pop(assets);
        while (!work_id) {
            work_id = assets_work_pop(assets);
            if (!work_id) {
                SDL_WaitCondition(assets->upload_cv, assets->upload_mutex);
            }
        }
        Texture_Upload_Work *work = &assets->work[work_id];
        Texture_Slot_ID slot_id = work->id;
        SDL_UnlockMutex(assets->upload_mutex);

        SDL_LockMutex(textures->mutex);
        char filename[256];
        Texture_Slot *slot = &textures->slots[slot_id];
        filename_from_path(slot->uri, filename, sizeof(filename));
        SDL_UnlockMutex(textures->mutex);

        int w, h;
        uint8_t *data = assets_get_data(assets, thread_index, filename, &w, &h);

        if (data) {
            SDL_GPUTexture *tex = upload_bitmap(device,
                &(Bitmap){
                    .pixels = data,
                    .width = w, .height = h,
                    .pitch = w*4,
                }
            );

            if (tex) {
                SDL_LockMutex(textures->mutex);
                slot->state = Texture_Slot_State_Loaded;
                slot->gpu_handle = tex;
                SDL_UnlockMutex(textures->mutex);
            } else {
                printf("ERROR (Thread %d): failed to upload texture - %s.\n", thread_index, filename);
            }
        } else {
            printf("ERROR (Thread %d): Failed to get data - %s\n", thread_index, slot->uri);
        }
    }
    return 0;
}

static void assets_setup(Assets *assets, void *memory, size_t memory_size) {
    SDL_IOStream *pack_stream = SDL_IOFromFile("textures.pack", "rb");
    assert(pack_stream);

    // read header
    assert(SDL_ReadIO(pack_stream, &assets->header, sizeof(Pack_Header)) == sizeof(Pack_Header));
    assert(assets->header.magic == PACK_MAGIC_NUMBER);
    uint32_t count = assets->header.count;

    // read entries
    size_t entries_size = count*sizeof(Pack_Entry);
    assert(memory_size >= entries_size);
    assert(SDL_ReadIO(pack_stream, memory, entries_size) == entries_size);
    assets->entries = (Pack_Entry *)memory;
    assets->entry_count = count;

    SDL_CloseIO(pack_stream);

    size_t vram_cap = query_vram();
    printf("VRAM: %zu bytes. Texture quality: ", vram_cap);
    if (vram_cap >= GiB(6)) {
        assets->min_mip_level = 0;
        printf("4K\n");
    } else if (vram_cap >= GiB(2)) {
        assets->min_mip_level = 1;
        printf("2K\n");
    } else {
        assets->min_mip_level = 2;
        printf("1K\n");
    }

    assets->upload_mutex = SDL_CreateMutex();
    assets->upload_cv = SDL_CreateCondition();
}

static void render_setup(Buffer *memory, SDL_Window *window) {
    Render_State *r = (Render_State *)memory->data;
    size_t remaining_size = memory->size;
    assert(sizeof(*r) <= remaining_size);
    remaining_size -= sizeof(*r);

    size_t asset_memory_size = GiB(1);
    assert(asset_memory_size <= remaining_size);
    void *asset_memory = (uint8_t *)memory->data + memory->size - remaining_size;
    remaining_size -= asset_memory_size;

    size_t permanent_memory_size = MiB(512);
    assert(permanent_memory_size <= remaining_size);
    void *permanent_memory = (uint8_t *)memory->data + memory->size - remaining_size;
    remaining_size -= permanent_memory_size;

    size_t scratch_arena_size = remaining_size;
    void *scratch_memory = memory->data + memory->size - remaining_size;
    remaining_size -= scratch_arena_size;

    r->device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, true, NULL);
    if (!r->device) abort();
    SDL_ClaimWindowForGPUDevice(r->device, window);

    r->permanent_arena = arena_init(permanent_memory, permanent_memory_size);
    r->scratch_arena = arena_init(scratch_memory, scratch_arena_size);

    initialize_view(r);

    // allocate a large transfer buffer
    uint32_t transfer_buffer_size = GiB(1);
    SDL_GPUTransferBufferCreateInfo transfer_info = {
        .size = transfer_buffer_size,
        .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
    };
    SDL_GPUTransferBuffer *transfer_buf = SDL_CreateGPUTransferBuffer(r->device, &transfer_info);

    // partition the buffer for vertices and indices
    uint8_t *data = (uint8_t *)SDL_MapGPUTransferBuffer(r->device, transfer_buf, false);
    Vertex *vertices = (Vertex *)data;
    size_t vertex_size_capacity = MiB(768);
    size_t vert_cap = vertex_size_capacity/sizeof(Vertex);

    uint32_t *indices = (uint32_t *)(data + vertex_size_capacity);
    size_t index_size_capacity = transfer_buffer_size - vertex_size_capacity;
    size_t index_cap = index_size_capacity/sizeof(*indices);

    // fill the buffer
    load_scene(r, vertices, (int)vert_cap, indices, (int)index_cap);
    SDL_UnmapGPUTransferBuffer(r->device, transfer_buf);

    // allocate GPU-side buffers
    uint32_t vertex_buffer_size = sizeof(Vertex)*r->vertex_count;
    SDL_GPUBufferCreateInfo vert_buf_info = {
        .size = vertex_buffer_size,
        .usage = SDL_GPU_BUFFERUSAGE_VERTEX,
    };
    r->vertex_buffer = SDL_CreateGPUBuffer(r->device, &vert_buf_info);
        
    uint32_t index_buffer_size = sizeof(*indices)*r->index_count;
    SDL_GPUBufferCreateInfo index_buf_info = {
        .size = index_buffer_size,
        .usage = SDL_GPU_BUFFERUSAGE_INDEX,
    };
    r->index_buffer = SDL_CreateGPUBuffer(r->device, &index_buf_info);

    // upload the data to GPU-side buffers
    upload_buffer(r->device, r->vertex_buffer, 0, transfer_buf, 0, (uint32_t)vertex_buffer_size);
    upload_buffer(r->device, r->index_buffer, 0, transfer_buf, (uint32_t)vertex_size_capacity, (uint32_t)index_buffer_size);
    SDL_ReleaseGPUTransferBuffer(r->device, transfer_buf);

    uint8_t white_pixels[] = { 
        255, 255, 255, 255,
        255, 255, 255, 255,
        255, 255, 255, 255,
        255, 255, 255, 255,
    };
    r->blank_texture = upload_bitmap(r->device, 
        &(Bitmap){
            .pixels = white_pixels,
            .width = 2, .height = 2,
            .pitch = 4*2,
        }
    );

    r->sampler = SDL_CreateGPUSampler(r->device, 
        &(SDL_GPUSamplerCreateInfo){
            .min_filter = SDL_GPU_FILTER_LINEAR,
            .mag_filter = SDL_GPU_FILTER_LINEAR,
            .mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_LINEAR,
            .address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_REPEAT,
            .address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_REPEAT,
            .address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_REPEAT,
            .enable_anisotropy = true,
            .max_anisotropy = 16.0f,
            .max_lod = 1000.0f,
        }
    );

    create_pipeline(r, window);

    r->textures.mutex = SDL_CreateMutex();

    assets_setup(&r->assets, asset_memory, asset_memory_size);

    r->thread_count = SDL_GetNumLogicalCPUCores() - 1;
    r->threads = push_array(&r->permanent_arena, SDL_Thread *, r->thread_count);
    r->thread_ctxs = push_array(&r->permanent_arena, Thread_Context, r->thread_count);
    r->assets.streams = push_array(&r->permanent_arena, SDL_IOStream *, r->thread_count);
    for (int thread_idx = 0; thread_idx < r->thread_count; thread_idx += 1) {
        r->assets.streams[thread_idx] = SDL_IOFromFile("textures.blob", "rb");
        assert(r->assets.streams[thread_idx]);

        r->thread_ctxs[thread_idx] = (Thread_Context) {
            .arena = arena_alloc(GiB(1)),
            .r = r,
            .thread_index = thread_idx,
        };
        r->threads[thread_idx] = SDL_CreateThread(worker_thread_entry_point, 0, &r->thread_ctxs[thread_idx]);
    }
}

static void render(Buffer *memory, SDL_Window *window) {
    Render_State *r = (Render_State *)memory->data;
    assert(sizeof(*r) <= memory->size);

    update_view(r);

    SDL_GPUCommandBuffer *cmd_buf = SDL_AcquireGPUCommandBuffer(r->device);

    SDL_GPUTexture *swapchain_texture = NULL;
    uint32_t width, height;
    SDL_WaitAndAcquireGPUSwapchainTexture(cmd_buf, window, &swapchain_texture, &width, &height);

    if (swapchain_texture) {
        render_objects(r, cmd_buf, r->pipeline, swapchain_texture, width, height);
    }

    SDL_SubmitGPUCommandBuffer(cmd_buf);
}