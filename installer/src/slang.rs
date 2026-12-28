use std::collections::HashMap;
use std::ffi::{CStr, c_char, c_int};
use std::path::Path;

use librashader_common::map::{FastHashMap, ShortString};
use librashader_common::{FilterMode, ImageFormat, Size, WrapMode};
use librashader_pack::ShaderPresetPack;
use librashader_preprocess::ShaderSource;
use librashader_presets::{PassMeta, ShaderFeatures, ShaderPreset};
use librashader_reflect::back::targets::SPIRV;
use librashader_reflect::back::FromCompilation;
use librashader_reflect::front::SpirvCompilation;
use librashader_reflect::reflect::naga::Naga;
use librashader_reflect::reflect::semantics::{
    MemberOffset, ShaderSemantics, TextureSemantics, UniformBinding, UniqueSemantics,
};
use librashader_reflect::reflect::ReflectShader;
use librashader_runtime::image::{Image, UVDirection, RGBA8};
use librashader_runtime::parameters::RuntimeParameters;
use librashader_runtime::scaling::ViewportSize;
use librashader_runtime::uniforms::{NoUniformBinder, UniformStorage};
use rspirv::binary::{Assemble, Disassemble};
use rspirv::dr::{Instruction, Loader, Module, Operand};
use spirv::{Decoration, Op, StorageClass};

// Y-flipped MVP matrices for SDL_GPU (Vulkan NDC +Y is down while our quad UVs have origin at top-left).
#[rustfmt::skip]
const OFFSCREEN_MVP: [f32; 16] = [
    1.0,  0.0, 0.0, 0.0,
    0.0, -1.0, 0.0, 0.0,
    0.0,  0.0, 1.0, 0.0,
    0.0,  0.0, 0.0, 1.0,
];

#[rustfmt::skip]
const FINAL_MVP: [f32; 16] = [
     2.0,  0.0, 0.0, 0.0,
     0.0, -2.0, 0.0, 0.0,
     0.0,  0.0, 0.0, 0.0,
    -1.0,  1.0, 0.0, 1.0,
];

pub const AC_SLANG_FMT_R8G8B8A8_UNORM: i32 = 0;
pub const AC_SLANG_FMT_R8G8B8A8_SRGB: i32 = 1;
pub const AC_SLANG_FMT_R16G16B16A16_FLOAT: i32 = 2;
pub const AC_SLANG_FMT_R32G32B32A32_FLOAT: i32 = 3;
pub const AC_SLANG_FMT_R10G10B10A2_UNORM: i32 = 4;
pub const AC_SLANG_FMT_R16G16_FLOAT: i32 = 5;
pub const AC_SLANG_FMT_R8G8_UNORM: i32 = 6;
pub const AC_SLANG_FMT_R8_UNORM: i32 = 7;

pub const AC_SLANG_FILTER_NEAREST: i32 = 0;
pub const AC_SLANG_FILTER_LINEAR: i32 = 1;

pub const AC_SLANG_WRAP_CLAMP_TO_EDGE: i32 = 0;
pub const AC_SLANG_WRAP_REPEAT: i32 = 1;
pub const AC_SLANG_WRAP_MIRRORED_REPEAT: i32 = 2;

pub const AC_SLANG_TEX_ORIGINAL: i32 = 0;
pub const AC_SLANG_TEX_SOURCE: i32 = 1;
pub const AC_SLANG_TEX_HISTORY: i32 = 2;
pub const AC_SLANG_TEX_PASS_OUTPUT: i32 = 3;
pub const AC_SLANG_TEX_PASS_FEEDBACK: i32 = 4;
pub const AC_SLANG_TEX_USER_LUT: i32 = 5;

pub const AC_SLANG_STAGE_VERTEX: i32 = 0;
pub const AC_SLANG_STAGE_FRAGMENT: i32 = 1;

#[repr(C)]
#[derive(Copy, Clone, Default)]
pub struct AcSlangChainInfo {
    pub pass_count: i32,
    pub lut_count: i32,
    pub max_history: i32,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AcSlangPassDesc {
    pub vert_spv: *const u8,
    pub vert_spv_len: usize,
    pub frag_spv: *const u8,
    pub frag_spv_len: usize,
    pub vert_num_samplers: u32,
    pub vert_num_ubos: u32,
    pub frag_num_samplers: u32,
    pub frag_num_ubos: u32,
    pub vert_ubo_slot: i32,
    pub vert_pcb_slot: i32,
    pub frag_ubo_slot: i32,
    pub frag_pcb_slot: i32,
    pub format: i32,
    pub filter: i32,
    pub wrap: i32,
    pub mipmap_input: i32,
    pub srgb_framebuffer: i32,
    pub uses_feedback: i32,
    pub frame_count_mod: i32,
    pub binding_count: i32,
}

#[repr(C)]
#[derive(Copy, Clone, Default, Debug)]
pub struct AcSlangBinding {
    pub stage: i32,
    pub slot: u32,
    pub semantic: i32,
    pub index: i32,
    pub filter: i32,
    pub wrap: i32,
    pub mipmap: i32,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AcSlangLutDesc {
    pub rgba: *const u8,
    pub rgba_len: usize,
    pub width: u32,
    pub height: u32,
    pub filter: i32,
    pub wrap: i32,
    pub mipmap: i32,
}

#[repr(C)]
#[derive(Copy, Clone, Default)]
pub struct AcSlangSizePair {
    pub w: u32,
    pub h: u32,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AcSlangPassUniforms {
    pub ubo_ptr: *const u8,
    pub ubo_len: usize,
    pub pcb_ptr: *const u8,
    pub pcb_len: usize,
}

struct CompiledLut {
    rgba: Vec<u8>,
    width: u32,
    height: u32,
    filter: i32,
    wrap: i32,
    mipmap: i32,
}

struct CompiledPass {
    meta: PassMeta,
    source: ShaderSource,
    vert_spv: Vec<u8>,
    frag_spv: Vec<u8>,
    vert_num_samplers: u32,
    vert_num_ubos: u32,
    frag_num_samplers: u32,
    frag_num_ubos: u32,
    vert_ubo_slot: i32,
    vert_pcb_slot: i32,
    frag_ubo_slot: i32,
    frag_pcb_slot: i32,
    format: i32,
    filter: i32,
    wrap: i32,
    mipmap_input: i32,
    srgb_framebuffer: i32,
    uses_feedback: bool,
    frame_count_mod: i32,
    bindings: Vec<AcSlangBinding>,
    uniform_bindings: FastHashMap<UniformBinding, MemberOffset>,
    uniform_storage: UniformStorage<NoUniformBinder, Option<()>, Box<[u8]>, Box<[u8]>, ()>,
}

pub struct AcSlangChain {
    passes: Vec<CompiledPass>,
    luts: Vec<CompiledLut>,
    params: RuntimeParameters,
    max_history: usize,
}

struct LoweredStage {
    spv_bytes: Vec<u8>,
    num_samplers: u32,
    num_ubos: u32,
    ubo_slot: i32,
    pcb_slot: i32,
    sampler_slot_map: HashMap<u32, u32>, // original binding -> SDL_GPU slot
}

fn words_to_bytes(words: &[u32]) -> Vec<u8> {
    let mut out = Vec::with_capacity(words.len() * 4);
    for w in words {
        out.extend_from_slice(&w.to_le_bytes());
    }
    out
}

fn map_image_format(fmt: ImageFormat) -> i32 {
    match fmt {
        ImageFormat::R8G8B8A8Srgb => AC_SLANG_FMT_R8G8B8A8_SRGB,
        ImageFormat::R16G16B16A16Sfloat => AC_SLANG_FMT_R16G16B16A16_FLOAT,
        ImageFormat::R32G32B32A32Sfloat => AC_SLANG_FMT_R32G32B32A32_FLOAT,
        ImageFormat::A2B10G10R10UnormPack32 => AC_SLANG_FMT_R10G10B10A2_UNORM,
        ImageFormat::R16G16Sfloat => AC_SLANG_FMT_R16G16_FLOAT,
        ImageFormat::R8G8Unorm => AC_SLANG_FMT_R8G8_UNORM,
        ImageFormat::R8Unorm => AC_SLANG_FMT_R8_UNORM,
        _ => AC_SLANG_FMT_R8G8B8A8_UNORM,
    }
}

fn map_filter(mode: FilterMode) -> i32 {
    match mode {
        FilterMode::Linear => AC_SLANG_FILTER_LINEAR,
        _ => AC_SLANG_FILTER_NEAREST,
    }
}

fn compile_raw_spirv(source: &ShaderSource) -> Result<(Vec<u32>, Vec<u32>), String> {
    let compiler =
        glslang::Compiler::acquire().ok_or_else(|| "failed to acquire glslang compiler".to_string())?;
    let options = glslang::CompilerOptions {
        source_language: glslang::SourceLanguage::GLSL,
        target: glslang::Target::Vulkan {
            version: glslang::VulkanVersion::Vulkan1_0,
            spirv_version: glslang::SpirvVersion::SPIRV1_0,
        },
        version_profile: None,
        messages: glslang::ShaderMessage::DEFAULT,
    };
    let vs_src = glslang::ShaderSource::from(source.vertex.as_str());
    let vs_in = glslang::ShaderInput::new(&vs_src, glslang::ShaderStage::Vertex, &options, None, None)
        .map_err(|e| format!("vertex preprocess failed: {e}"))?;
    let vs = compiler
        .create_shader(vs_in)
        .map_err(|e| format!("vertex create failed: {e}"))?
        .compile()
        .map_err(|e| format!("vertex compile failed: {e}"))?;

    let fs_src = glslang::ShaderSource::from(source.fragment.as_str());
    let fs_in =
        glslang::ShaderInput::new(&fs_src, glslang::ShaderStage::Fragment, &options, None, None)
            .map_err(|e| format!("fragment preprocess failed: {e}"))?;
    let fs = compiler
        .create_shader(fs_in)
        .map_err(|e| format!("fragment create failed: {e}"))?
        .compile()
        .map_err(|e| format!("fragment compile failed: {e}"))?;

    Ok((vs, fs))
}

fn map_wrap(mode: WrapMode) -> i32 {
    match mode {
        WrapMode::Repeat => AC_SLANG_WRAP_REPEAT,
        WrapMode::MirroredRepeat => AC_SLANG_WRAP_MIRRORED_REPEAT,
        _ => AC_SLANG_WRAP_CLAMP_TO_EDGE,
    }
}

fn make_size_vec4(w: u32, h: u32) -> [f32; 4] {
    let fw = w.max(1) as f32;
    let fh = h.max(1) as f32;
    [fw, fh, 1.0 / fw, 1.0 / fh]
}

fn lower_spirv_for_sdl_gpu(words: &[u32], is_fragment: bool) -> Result<LoweredStage, String> {
    let mut loader = Loader::new();
    rspirv::binary::parse_words(words, &mut loader)
        .map_err(|e| format!("SPIR-V parse failed: {e}"))?;
    let mut module: Module = loader.module();

    let sampler_set = if is_fragment { 2u32 } else { 0u32 };
    let ubo_set = if is_fragment { 3u32 } else { 1u32 };

    // Identify global uniform, push-constant, and sampled-image variables before rewriting.
    let mut orig_ubo_vars: Vec<u32> = Vec::new();
    let mut orig_pcb_vars: Vec<u32> = Vec::new();
    let mut sampler_vars: Vec<u32> = Vec::new();

    for inst in &module.types_global_values {
        if inst.class.opcode == Op::Variable {
            let Some(var_id) = inst.result_id else {
                continue;
            };
            if let Some(Operand::StorageClass(sc)) = inst.operands.first() {
                match *sc {
                    StorageClass::Uniform => orig_ubo_vars.push(var_id),
                    StorageClass::PushConstant => orig_pcb_vars.push(var_id),
                    StorageClass::UniformConstant => sampler_vars.push(var_id),
                    _ => {}
                }
            }
        }
    }

    // Read existing Binding decorations for sorting sampler slots deterministically.
    let mut orig_bindings: HashMap<u32, u32> = HashMap::new();
    for inst in &module.annotations {
        if inst.class.opcode == Op::Decorate && inst.operands.len() >= 3 {
            if let (
                Operand::IdRef(target),
                Operand::Decoration(Decoration::Binding),
                Operand::LiteralBit32(b),
            ) = (&inst.operands[0], &inst.operands[1], &inst.operands[2])
            {
                orig_bindings.insert(*target, *b);
            }
        }
    }

    let mut sorted_samplers: Vec<(u32, u32)> = sampler_vars
        .into_iter()
        .map(|id| (orig_bindings.get(&id).copied().unwrap_or(0), id))
        .collect();
    sorted_samplers.sort_by_key(|&(binding, id)| (binding, id));

    let mut sampler_slot_map: HashMap<u32, u32> = HashMap::new();
    let mut target_set_map: HashMap<u32, u32> = HashMap::new();
    let mut target_bind_map: HashMap<u32, u32> = HashMap::new();

    for (slot, (orig_b, var_id)) in sorted_samplers.iter().enumerate() {
        let s = slot as u32;
        sampler_slot_map.insert(*orig_b, s);
        target_set_map.insert(*var_id, sampler_set);
        target_bind_map.insert(*var_id, s);
    }

    let mut next_ubo_slot = 0u32;
    let mut ubo_slot = -1i32;
    let mut pcb_slot = -1i32;

    if !orig_ubo_vars.is_empty() {
        ubo_slot = next_ubo_slot as i32;
        for var_id in &orig_ubo_vars {
            target_set_map.insert(*var_id, ubo_set);
            target_bind_map.insert(*var_id, next_ubo_slot);
            next_ubo_slot += 1;
        }
    }
    if !orig_pcb_vars.is_empty() {
        pcb_slot = next_ubo_slot as i32;
        for var_id in &orig_pcb_vars {
            target_set_map.insert(*var_id, ubo_set);
            target_bind_map.insert(*var_id, next_ubo_slot);
            next_ubo_slot += 1;
        }
    }

    // Rewrite every PushConstant StorageClass operand to Uniform across types, pointers, and variables.
    for inst in module.all_inst_iter_mut() {
        for op in &mut inst.operands {
            if matches!(op, Operand::StorageClass(StorageClass::PushConstant)) {
                *op = Operand::StorageClass(StorageClass::Uniform);
            }
        }
    }

    // Rewrite existing DescriptorSet / Binding decorations and track which variables had them.
    let mut had_set: HashMap<u32, bool> = HashMap::new();
    let mut had_bind: HashMap<u32, bool> = HashMap::new();
    for inst in &mut module.annotations {
        if inst.class.opcode == Op::Decorate && inst.operands.len() >= 3 {
            if let (Operand::IdRef(target), Operand::Decoration(dec)) =
                (&inst.operands[0], &inst.operands[1])
            {
                let target = *target;
                let dec = *dec;
                if dec == Decoration::DescriptorSet {
                    if let Some(&new_set) = target_set_map.get(&target) {
                        inst.operands[2] = Operand::LiteralBit32(new_set);
                        had_set.insert(target, true);
                    }
                } else if dec == Decoration::Binding {
                    if let Some(&new_bind) = target_bind_map.get(&target) {
                        inst.operands[2] = Operand::LiteralBit32(new_bind);
                        had_bind.insert(target, true);
                    }
                }
            }
        }
    }

    // Add missing DescriptorSet and Binding decorations (required for lowered PushConstant vars).
    let mut extra_decs: Vec<Instruction> = Vec::new();
    for (&var_id, &new_set) in &target_set_map {
        if !had_set.get(&var_id).copied().unwrap_or(false) {
            extra_decs.push(Instruction::new(
                Op::Decorate,
                None,
                None,
                vec![
                    Operand::IdRef(var_id),
                    Operand::Decoration(Decoration::DescriptorSet),
                    Operand::LiteralBit32(new_set),
                ],
            ));
        }
    }
    for (&var_id, &new_bind) in &target_bind_map {
        if !had_bind.get(&var_id).copied().unwrap_or(false) {
            extra_decs.push(Instruction::new(
                Op::Decorate,
                None,
                None,
                vec![
                    Operand::IdRef(var_id),
                    Operand::Decoration(Decoration::Binding),
                    Operand::LiteralBit32(new_bind),
                ],
            ));
        }
    }
    module.annotations.extend(extra_decs);

    let out_words = module.assemble();
    Ok(LoweredStage {
        spv_bytes: words_to_bytes(&out_words),
        num_samplers: sorted_samplers.len() as u32,
        num_ubos: next_ubo_slot,
        ubo_slot,
        pcb_slot,
        sampler_slot_map,
    })
}

fn insert_pass_semantics_for_chain(
    uniform_semantics: &mut FastHashMap<ShortString, librashader_reflect::reflect::semantics::UniformSemantic>,
    texture_semantics: &mut FastHashMap<ShortString, librashader_reflect::reflect::semantics::Semantic<TextureSemantics>>,
    alias: Option<&ShortString>,
    index: usize,
) {
    use librashader_reflect::reflect::semantics::{Semantic, UniformSemantic};
    let Some(alias) = alias else {
        return;
    };
    if alias.trim().is_empty() {
        return;
    }
    texture_semantics.insert(
        alias.clone(),
        Semantic {
            semantics: TextureSemantics::PassOutput,
            index,
        },
    );
    let mut alias_size = alias.clone();
    alias_size.push_str("Size");
    uniform_semantics.insert(
        alias_size,
        UniformSemantic::Texture(Semantic {
            semantics: TextureSemantics::PassOutput,
            index,
        }),
    );
    let mut alias_fb = alias.clone();
    alias_fb.push_str("Feedback");
    texture_semantics.insert(
        alias_fb,
        Semantic {
            semantics: TextureSemantics::PassFeedback,
            index,
        },
    );
    let mut alias_fb_size = alias.clone();
    alias_fb_size.push_str("FeedbackSize");
    uniform_semantics.insert(
        alias_fb_size,
        UniformSemantic::Texture(Semantic {
            semantics: TextureSemantics::PassFeedback,
            index,
        }),
    );
}

fn load_preset_internal(path: &Path) -> Result<AcSlangChain, String> {
    let preset = ShaderPreset::try_parse(path, ShaderFeatures::NONE)
        .map_err(|e| format!("preset parse failed: {e}"))?;
    let pack = ShaderPresetPack::load_from_preset::<Box<dyn std::error::Error + Send + Sync>>(preset)
        .map_err(|e| format!("preset load failed: {e}"))?;

    let params = RuntimeParameters::new(&pack);

    let mut luts = Vec::with_capacity(pack.textures.len());
    for tex in &pack.textures {
        let img = Image::<RGBA8>::load_from_buffer(tex.data.clone(), UVDirection::TopLeft)
            .map_err(|e| format!("LUT '{}' decode failed: {e}", tex.meta.name))?;
        luts.push(CompiledLut {
            rgba: img.bytes,
            width: img.size.width,
            height: img.size.height,
            filter: map_filter(tex.meta.filter_mode),
            wrap: map_wrap(tex.meta.wrap_mode),
            mipmap: if tex.meta.mipmap { 1 } else { 0 },
        });
    }

    // Build shared semantic maps matching librashader-reflect's preset compiler.
    use librashader_reflect::reflect::semantics::{Semantic, UniformSemantic};
    let mut uniform_semantics = FastHashMap::default();
    let mut texture_semantics = FastHashMap::default();
    for pass in &pack.passes {
        for p in pass.data.parameters.values() {
            uniform_semantics.insert(
                p.id.clone(),
                UniformSemantic::Unique(Semantic {
                    semantics: UniqueSemantics::FloatParameter,
                    index: (),
                }),
            );
        }
        insert_pass_semantics_for_chain(
            &mut uniform_semantics,
            &mut texture_semantics,
            pass.meta.alias.as_ref(),
            pass.meta.id as usize,
        );
        insert_pass_semantics_for_chain(
            &mut uniform_semantics,
            &mut texture_semantics,
            pass.data.name.as_ref(),
            pass.meta.id as usize,
        );
    }
    for (idx, tex) in pack.textures.iter().enumerate() {
        let mut size_name = tex.meta.name.clone();
        size_name.push_str("Size");
        texture_semantics.insert(
            tex.meta.name.clone(),
            Semantic {
                semantics: TextureSemantics::User,
                index: idx,
            },
        );
        uniform_semantics.insert(
            size_name,
            UniformSemantic::Texture(Semantic {
                semantics: TextureSemantics::User,
                index: idx,
            }),
        );
    }
    let semantics = ShaderSemantics {
        uniform_semantics,
        texture_semantics,
    };

    let pass_metas: Vec<PassMeta> = pack.passes.iter().map(|p| p.meta.clone()).collect();
    let mut compiled_passes = Vec::with_capacity(pack.passes.len());
    let mut max_history = 0usize;
    let mut feedback_used = vec![false; pack.passes.len()];

    for (pass_idx, pass_res) in pack.passes.into_iter().enumerate() {
        let (raw_vert, raw_frag) = compile_raw_spirv(&pass_res.data)
            .map_err(|e| format!("pass {pass_idx} GLSL->SPIR-V failed: {e}"))?;

        let compiled = SpirvCompilation::try_from(&pass_res.data)
            .map_err(|e| format!("pass {pass_idx} reflect compile failed: {e}"))?;

        let mut reflector =
            <SPIRV as FromCompilation<SpirvCompilation, Naga>>::from_compilation(compiled)
                .map_err(|e| format!("pass {pass_idx} reflect init failed: {e}"))?;
        let reflection = reflector
            .reflect(pass_idx, &semantics)
            .map_err(|e| format!("pass {pass_idx} reflect failed: {e}"))?;

        let vert = lower_spirv_for_sdl_gpu(&raw_vert, false)
            .map_err(|e| format!("pass {pass_idx} vertex lower failed: {e}"))?;
        let frag = lower_spirv_for_sdl_gpu(&raw_frag, true)
            .map_err(|e| format!("pass {pass_idx} fragment lower failed: {e}"))?;

        let mut bindings = Vec::new();
        for (sem, tex_bind) in &reflection.meta.texture_meta {
            let (sem_id, filter, wrap, mipmap) = match sem.semantics {
                TextureSemantics::Original => {
                    let m0 = &pass_metas[0];
                    (
                        AC_SLANG_TEX_ORIGINAL,
                        map_filter(m0.filter),
                        map_wrap(m0.wrap_mode),
                        if pass_res.meta.mipmap_input { 1 } else { 0 },
                    )
                }
                TextureSemantics::Source => {
                    let ms = if pass_idx == 0 {
                        &pass_metas[0]
                    } else {
                        &pass_metas[pass_idx - 1]
                    };
                    (
                        AC_SLANG_TEX_SOURCE,
                        map_filter(ms.filter),
                        map_wrap(ms.wrap_mode),
                        if pass_res.meta.mipmap_input { 1 } else { 0 },
                    )
                }
                TextureSemantics::OriginalHistory => {
                    if sem.index > max_history {
                        max_history = sem.index;
                    }
                    let m0 = &pass_metas[0];
                    (
                        AC_SLANG_TEX_HISTORY,
                        map_filter(m0.filter),
                        map_wrap(m0.wrap_mode),
                        if pass_res.meta.mipmap_input { 1 } else { 0 },
                    )
                }
                TextureSemantics::PassOutput => {
                    let mk = pass_metas.get(sem.index).unwrap_or(&pass_res.meta);
                    (
                        AC_SLANG_TEX_PASS_OUTPUT,
                        map_filter(mk.filter),
                        map_wrap(mk.wrap_mode),
                        if mk.mipmap_input { 1 } else { 0 },
                    )
                }
                TextureSemantics::PassFeedback => {
                    if let Some(flag) = feedback_used.get_mut(sem.index) {
                        *flag = true;
                    }
                    let mk = pass_metas.get(sem.index).unwrap_or(&pass_res.meta);
                    (
                        AC_SLANG_TEX_PASS_FEEDBACK,
                        map_filter(mk.filter),
                        map_wrap(mk.wrap_mode),
                        if mk.mipmap_input { 1 } else { 0 },
                    )
                }
                TextureSemantics::User => {
                    if let Some(lut) = luts.get(sem.index) {
                        (AC_SLANG_TEX_USER_LUT, lut.filter, lut.wrap, lut.mipmap)
                    } else {
                        (
                            AC_SLANG_TEX_USER_LUT,
                            AC_SLANG_FILTER_LINEAR,
                            AC_SLANG_WRAP_CLAMP_TO_EDGE,
                            0,
                        )
                    }
                }
            };

            if let Some(&slot) = vert.sampler_slot_map.get(&tex_bind.binding) {
                bindings.push(AcSlangBinding {
                    stage: AC_SLANG_STAGE_VERTEX,
                    slot,
                    semantic: sem_id,
                    index: sem.index as i32,
                    filter,
                    wrap,
                    mipmap,
                });
            }
            if let Some(&slot) = frag.sampler_slot_map.get(&tex_bind.binding) {
                bindings.push(AcSlangBinding {
                    stage: AC_SLANG_STAGE_FRAGMENT,
                    slot,
                    semantic: sem_id,
                    index: sem.index as i32,
                    filter,
                    wrap,
                    mipmap,
                });
            }
        }
        bindings.sort_by_key(|b| (b.stage, b.slot));

        let mut uniform_bindings = FastHashMap::default();
        for (u, meta) in &reflection.meta.unique_meta {
            uniform_bindings.insert(UniformBinding::SemanticVariable(*u), meta.offset);
        }
        for (t, meta) in &reflection.meta.texture_size_meta {
            uniform_bindings.insert(UniformBinding::TextureSize(*t), meta.offset);
        }
        for (p, meta) in &reflection.meta.parameter_meta {
            uniform_bindings.insert(UniformBinding::Parameter(p.clone()), meta.offset);
        }

        let ubo_size = reflection.ubo.as_ref().map_or(0, |u| u.size as usize);
        let pcb_size = reflection.push_constant.as_ref().map_or(0, |p| p.size as usize);
        let uniform_storage = UniformStorage::new(ubo_size, pcb_size);

        let eff_format = pass_res
            .meta
            .get_format_override()
            .unwrap_or(pass_res.data.format);

        compiled_passes.push(CompiledPass {
            meta: pass_res.meta,
            source: pass_res.data,
            vert_spv: vert.spv_bytes,
            frag_spv: frag.spv_bytes,
            vert_num_samplers: vert.num_samplers,
            vert_num_ubos: vert.num_ubos,
            frag_num_samplers: frag.num_samplers,
            frag_num_ubos: frag.num_ubos,
            vert_ubo_slot: vert.ubo_slot,
            vert_pcb_slot: vert.pcb_slot,
            frag_ubo_slot: frag.ubo_slot,
            frag_pcb_slot: frag.pcb_slot,
            format: map_image_format(eff_format),
            filter: map_filter(pass_metas[pass_idx].filter),
            wrap: map_wrap(pass_metas[pass_idx].wrap_mode),
            mipmap_input: if pass_metas[pass_idx].mipmap_input { 1 } else { 0 },
            srgb_framebuffer: if pass_metas[pass_idx].srgb_framebuffer { 1 } else { 0 },
            uses_feedback: false,
            frame_count_mod: pass_metas[pass_idx].frame_count_mod as i32,
            bindings,
            uniform_bindings,
            uniform_storage,
        });
    }

    for (idx, used) in feedback_used.into_iter().enumerate() {
        if let Some(p) = compiled_passes.get_mut(idx) {
            p.uses_feedback = used;
        }
    }

    Ok(AcSlangChain {
        passes: compiled_passes,
        luts,
        params,
        max_history,
    })
}

fn write_err(err_buf: *mut c_char, err_sz: usize, msg: &str) {
    if err_buf.is_null() || err_sz == 0 {
        return;
    }
    let bytes = msg.as_bytes();
    let n = bytes.len().min(err_sz - 1);
    unsafe {
        std::ptr::copy_nonoverlapping(bytes.as_ptr(), err_buf as *mut u8, n);
        *err_buf.add(n) = 0;
    }
}

#[no_mangle]
pub extern "C" fn ac_slang_load_preset(
    path: *const c_char,
    err_buf: *mut c_char,
    err_sz: usize,
) -> *mut AcSlangChain {
    if path.is_null() {
        write_err(err_buf, err_sz, "null preset path");
        return std::ptr::null_mut();
    }
    let cstr = unsafe { CStr::from_ptr(path) };
    let Ok(s) = cstr.to_str() else {
        write_err(err_buf, err_sz, "invalid UTF-8 preset path");
        return std::ptr::null_mut();
    };
    match load_preset_internal(Path::new(s)) {
        Ok(chain) => Box::into_raw(Box::new(chain)),
        Err(e) => {
            write_err(err_buf, err_sz, &e);
            std::ptr::null_mut()
        }
    }
}

#[no_mangle]
pub extern "C" fn ac_slang_free_chain(chain: *mut AcSlangChain) {
    if !chain.is_null() {
        unsafe {
            drop(Box::from_raw(chain));
        }
    }
}

#[no_mangle]
pub extern "C" fn ac_slang_chain_info(chain: *const AcSlangChain, out: *mut AcSlangChainInfo) -> c_int {
    if chain.is_null() || out.is_null() {
        return 0;
    }
    let c = unsafe { &*chain };
    unsafe {
        *out = AcSlangChainInfo {
            pass_count: c.passes.len() as i32,
            lut_count: c.luts.len() as i32,
            max_history: c.max_history as i32,
        };
    }
    1
}

#[no_mangle]
pub extern "C" fn ac_slang_get_pass(
    chain: *const AcSlangChain,
    pass_idx: c_int,
    out: *mut AcSlangPassDesc,
) -> c_int {
    if chain.is_null() || out.is_null() || pass_idx < 0 {
        return 0;
    }
    let c = unsafe { &*chain };
    let Some(p) = c.passes.get(pass_idx as usize) else {
        return 0;
    };
    unsafe {
        *out = AcSlangPassDesc {
            vert_spv: p.vert_spv.as_ptr(),
            vert_spv_len: p.vert_spv.len(),
            frag_spv: p.frag_spv.as_ptr(),
            frag_spv_len: p.frag_spv.len(),
            vert_num_samplers: p.vert_num_samplers,
            vert_num_ubos: p.vert_num_ubos,
            frag_num_samplers: p.frag_num_samplers,
            frag_num_ubos: p.frag_num_ubos,
            vert_ubo_slot: p.vert_ubo_slot,
            vert_pcb_slot: p.vert_pcb_slot,
            frag_ubo_slot: p.frag_ubo_slot,
            frag_pcb_slot: p.frag_pcb_slot,
            format: p.format,
            filter: p.filter,
            wrap: p.wrap,
            mipmap_input: p.mipmap_input,
            srgb_framebuffer: p.srgb_framebuffer,
            uses_feedback: if p.uses_feedback { 1 } else { 0 },
            frame_count_mod: p.frame_count_mod,
            binding_count: p.bindings.len() as i32,
        };
    }
    1
}

#[no_mangle]
pub extern "C" fn ac_slang_get_pass_bindings(
    chain: *const AcSlangChain,
    pass_idx: c_int,
    out: *mut AcSlangBinding,
    max_out: c_int,
) -> c_int {
    if chain.is_null() || pass_idx < 0 {
        return 0;
    }
    let c = unsafe { &*chain };
    let Some(p) = c.passes.get(pass_idx as usize) else {
        return 0;
    };
    if out.is_null() || max_out <= 0 {
        return p.bindings.len() as c_int;
    }
    let n = p.bindings.len().min(max_out as usize);
    unsafe {
        std::ptr::copy_nonoverlapping(p.bindings.as_ptr(), out, n);
    }
    n as c_int
}

#[no_mangle]
pub extern "C" fn ac_slang_get_lut(
    chain: *const AcSlangChain,
    lut_idx: c_int,
    out: *mut AcSlangLutDesc,
) -> c_int {
    if chain.is_null() || out.is_null() || lut_idx < 0 {
        return 0;
    }
    let c = unsafe { &*chain };
    let Some(l) = c.luts.get(lut_idx as usize) else {
        return 0;
    };
    unsafe {
        *out = AcSlangLutDesc {
            rgba: l.rgba.as_ptr(),
            rgba_len: l.rgba.len(),
            width: l.width,
            height: l.height,
            filter: l.filter,
            wrap: l.wrap,
            mipmap: l.mipmap,
        };
    }
    1
}

#[no_mangle]
pub extern "C" fn ac_slang_calc_pass_size(
    chain: *const AcSlangChain,
    pass_idx: c_int,
    orig_w: u32,
    orig_h: u32,
    src_w: u32,
    src_h: u32,
    vp_w: u32,
    vp_h: u32,
    out_w: *mut u32,
    out_h: *mut u32,
) -> c_int {
    if chain.is_null() || out_w.is_null() || out_h.is_null() || pass_idx < 0 {
        return 0;
    }
    let c = unsafe { &*chain };
    let Some(p) = c.passes.get(pass_idx as usize) else {
        return 0;
    };
    let is_final = pass_idx as usize + 1 == c.passes.len();
    let res = if is_final && !p.meta.scaling.valid {
        Size::new(vp_w.max(1), vp_h.max(1))
    } else {
        Size::new(src_w.max(1), src_h.max(1)).scale_viewport(
            p.meta.scaling.clone(),
            Size::new(vp_w.max(1), vp_h.max(1)),
            Size::new(orig_w.max(1), orig_h.max(1)),
            None,
        )
    };
    unsafe {
        *out_w = res.width.max(1);
        *out_h = res.height.max(1);
    }
    1
}

#[no_mangle]
pub extern "C" fn ac_slang_prepare_pass(
    chain: *mut AcSlangChain,
    pass_idx: c_int,
    is_final: c_int,
    frame_count: u32,
    orig_w: u32,
    orig_h: u32,
    src_w: u32,
    src_h: u32,
    out_w: u32,
    out_h: u32,
    vp_w: u32,
    vp_h: u32,
    pass_sizes: *const AcSlangSizePair,
    pass_size_count: c_int,
    feedback_sizes: *const AcSlangSizePair,
    feedback_size_count: c_int,
    history_sizes: *const AcSlangSizePair,
    history_size_count: c_int,
    out: *mut AcSlangPassUniforms,
) -> c_int {
    if chain.is_null() || out.is_null() || pass_idx < 0 {
        return 0;
    }
    let c = unsafe { &mut *chain };
    let Some(p) = c.passes.get_mut(pass_idx as usize) else {
        return 0;
    };

    let p_sizes = if !pass_sizes.is_null() && pass_size_count > 0 {
        unsafe { std::slice::from_raw_parts(pass_sizes, pass_size_count as usize) }
    } else {
        &[]
    };
    let fb_sizes = if !feedback_sizes.is_null() && feedback_size_count > 0 {
        unsafe { std::slice::from_raw_parts(feedback_sizes, feedback_size_count as usize) }
    } else {
        &[]
    };
    let hist_sizes = if !history_sizes.is_null() && history_size_count > 0 {
        unsafe { std::slice::from_raw_parts(history_sizes, history_size_count as usize) }
    } else {
        &[]
    };

    let mvp = if is_final != 0 {
        &FINAL_MVP
    } else {
        &OFFSCREEN_MVP
    };
    let fc = if p.frame_count_mod > 0 {
        frame_count % (p.frame_count_mod as u32)
    } else {
        frame_count
    };
    let aspect = (vp_w.max(1) as f32) / (vp_h.max(1) as f32);

    for (binding, &offset) in &p.uniform_bindings {
        match binding {
            UniformBinding::SemanticVariable(sem) => match sem {
                UniqueSemantics::MVP => p.uniform_storage.bind_mat4(offset, mvp, None, &()),
                UniqueSemantics::Output => {
                    p.uniform_storage
                        .bind_vec4(offset, make_size_vec4(out_w, out_h), None, &())
                }
                UniqueSemantics::FinalViewport => {
                    p.uniform_storage
                        .bind_vec4(offset, make_size_vec4(vp_w, vp_h), None, &())
                }
                UniqueSemantics::FrameCount => p.uniform_storage.bind_scalar(offset, fc, None, &()),
                UniqueSemantics::FrameDirection => {
                    p.uniform_storage.bind_scalar(offset, 1i32, None, &())
                }
                UniqueSemantics::FrameTimeDelta => {
                    p.uniform_storage.bind_scalar(offset, 16667u32, None, &())
                }
                UniqueSemantics::OriginalFPS => {
                    p.uniform_storage.bind_scalar(offset, 60.0f32, None, &())
                }
                UniqueSemantics::Rotation => {
                    p.uniform_storage.bind_scalar(offset, 0u32, None, &())
                }
                UniqueSemantics::OriginalAspect | UniqueSemantics::OriginalAspectRotated => {
                    p.uniform_storage.bind_scalar(offset, aspect, None, &())
                }
                UniqueSemantics::TotalSubFrames => {
                    p.uniform_storage.bind_scalar(offset, 1u32, None, &())
                }
                UniqueSemantics::CurrentSubFrame => {
                    p.uniform_storage.bind_scalar(offset, 1u32, None, &())
                }
                UniqueSemantics::HDRMode => p.uniform_storage.bind_scalar(offset, 0u32, None, &()),
                UniqueSemantics::BrightnessNits => {
                    p.uniform_storage.bind_scalar(offset, 200.0f32, None, &())
                }
                UniqueSemantics::Scanlines => {
                    p.uniform_storage.bind_scalar(offset, 0.0f32, None, &())
                }
                UniqueSemantics::SubpixelLayout => {
                    p.uniform_storage.bind_scalar(offset, 0u32, None, &())
                }
                UniqueSemantics::ExpandGamut => {
                    p.uniform_storage.bind_scalar(offset, 0u32, None, &())
                }
                UniqueSemantics::InverseTonemap => {
                    p.uniform_storage.bind_scalar(offset, 0.0f32, None, &())
                }
                UniqueSemantics::HDR10 => p.uniform_storage.bind_scalar(offset, 0.0f32, None, &()),
                _ => {}
            },
            UniformBinding::TextureSize(sem) => {
                let (w, h) = match sem.semantics {
                    TextureSemantics::Original => (orig_w, orig_h),
                    TextureSemantics::Source => (src_w, src_h),
                    TextureSemantics::OriginalHistory => hist_sizes
                        .get(sem.index)
                        .map_or((orig_w, orig_h), |s| (s.w, s.h)),
                    TextureSemantics::PassOutput => p_sizes
                        .get(sem.index)
                        .map_or((src_w, src_h), |s| (s.w, s.h)),
                    TextureSemantics::PassFeedback => fb_sizes
                        .get(sem.index)
                        .map_or((orig_w, orig_h), |s| (s.w, s.h)),
                    TextureSemantics::User => c
                        .luts
                        .get(sem.index)
                        .map_or((1, 1), |l| (l.width, l.height)),
                };
                p.uniform_storage
                    .bind_vec4(offset, make_size_vec4(w, h), None, &());
            }
            UniformBinding::Parameter(name) => {
                let val = c
                    .params
                    .parameters()
                    .get(name)
                    .copied()
                    .or_else(|| p.source.parameters.get(name).map(|meta| meta.initial))
                    .unwrap_or(0.0);
                p.uniform_storage.bind_scalar(offset, val, None, &());
            }
        }
    }

    let ubo = p.uniform_storage.inner_ubo();
    let pcb = p.uniform_storage.inner_push();
    unsafe {
        *out = AcSlangPassUniforms {
            ubo_ptr: ubo.as_ptr(),
            ubo_len: ubo.len(),
            pcb_ptr: pcb.as_ptr(),
            pcb_len: pcb.len(),
        };
    }
    1
}

#[allow(dead_code)]
fn _keep_imports_used(m: &Module) -> String {
    m.disassemble()
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::fs;
    use std::sync::atomic::{AtomicU64, Ordering};

    fn make_temp_dir(tag: &str) -> std::path::PathBuf {
        static NEXT: AtomicU64 = AtomicU64::new(1);
        let id = NEXT.fetch_add(1, Ordering::Relaxed);
        let dir = std::env::temp_dir().join(format!(
            "ac_slang_test_{}_{}_{}",
            std::process::id(),
            tag,
            id
        ));
        let _ = fs::remove_dir_all(&dir);
        fs::create_dir_all(&dir).unwrap();
        dir
    }

    fn assert_lowered_spv(spv_bytes: &[u8], is_fragment: bool) {
        assert!(spv_bytes.len() >= 20 && spv_bytes.len() % 4 == 0);
        let words: Vec<u32> = spv_bytes
            .chunks_exact(4)
            .map(|c| u32::from_le_bytes([c[0], c[1], c[2], c[3]]))
            .collect();
        let mut loader = Loader::new();
        rspirv::binary::parse_words(&words, &mut loader).expect("valid lowered SPIR-V");
        let module = loader.module();
        let mut saw_sampled_image = false;
        for inst in module.types_global_values.iter() {
            if inst.class.opcode == Op::TypeSampledImage {
                saw_sampled_image = true;
            }
        }
        if is_fragment {
            assert!(saw_sampled_image, "expected combined OpTypeSampledImage in fragment SPIR-V");
        }
        for inst in module.all_inst_iter() {
            for op in &inst.operands {
                assert!(
                    !matches!(op, Operand::StorageClass(StorageClass::PushConstant)),
                    "PushConstant storage class remained in lowered SPIR-V"
                );
            }
        }
        let expected_sampler_set = if is_fragment { 2 } else { 0 };
        let expected_ubo_set = if is_fragment { 3 } else { 1 };
        for inst in &module.types_global_values {
            if inst.class.opcode != Op::Variable {
                continue;
            }
            let var_id = inst.result_id.unwrap();
            let Some(Operand::StorageClass(sc)) = inst.operands.first() else {
                continue;
            };
            if *sc == StorageClass::Uniform || *sc == StorageClass::UniformConstant {
                let mut got_set = None;
                let mut got_bind = None;
                for ann in &module.annotations {
                    if ann.class.opcode == Op::Decorate && ann.operands.len() >= 3 {
                        if let Operand::IdRef(t) = ann.operands[0] {
                            if t == var_id {
                                match (&ann.operands[1], &ann.operands[2]) {
                                    (Operand::Decoration(Decoration::DescriptorSet), Operand::LiteralBit32(v)) => got_set = Some(*v),
                                    (Operand::Decoration(Decoration::Binding), Operand::LiteralBit32(v)) => got_bind = Some(*v),
                                    _ => {}
                                }
                            }
                        }
                    }
                }
                let exp_set = if *sc == StorageClass::Uniform {
                    expected_ubo_set
                } else {
                    expected_sampler_set
                };
                assert_eq!(got_set, Some(exp_set), "unexpected DescriptorSet for var {var_id}");
                assert!(got_bind.is_some(), "missing Binding for var {var_id}");
            }
        }
    }

    #[test]
    fn passthrough_preset_compiles_and_lowers() {
        let dir = make_temp_dir("pass");
        let shader_path = dir.join("pass.slang");
        let preset_path = dir.join("pass.slangp");
        fs::write(
            &shader_path,
            r#"#version 450
layout(push_constant) uniform Push {
    vec4 SourceSize;
    vec4 OriginalSize;
    vec4 OutputSize;
    uint FrameCount;
} params;
layout(std140, set = 0, binding = 0) uniform UBO {
    mat4 MVP;
} global;
#pragma stage vertex
layout(location = 0) in vec4 Position;
layout(location = 1) in vec2 TexCoord;
layout(location = 0) out vec2 vTexCoord;
void main() {
    gl_Position = global.MVP * Position;
    vTexCoord = TexCoord;
}
#pragma stage fragment
layout(location = 0) in vec2 vTexCoord;
layout(location = 0) out vec4 FragColor;
layout(set = 0, binding = 2) uniform sampler2D Source;
void main() {
    FragColor = texture(Source, vTexCoord);
}
"#,
        )
        .unwrap();
        fs::write(
            &preset_path,
            "shaders = 1\nshader0 = pass.slang\nfilter_linear0 = false\nwrap_mode0 = clamp_to_edge\n",
        )
        .unwrap();

        let mut chain = load_preset_internal(&preset_path).expect("load passthrough");
        assert_eq!(chain.passes.len(), 1);
        let p = &chain.passes[0];
        assert_lowered_spv(&p.vert_spv, false);
        assert_lowered_spv(&p.frag_spv, true);
        assert_eq!(p.vert_num_ubos, 2);
        assert_eq!(p.vert_ubo_slot, 0);
        assert_eq!(p.vert_pcb_slot, 1);
        assert_eq!(p.frag_num_samplers, 1);
        assert!(p.frag_pcb_slot >= 0);
        assert_eq!(p.bindings.len(), 1);
        assert_eq!(p.bindings[0].stage, AC_SLANG_STAGE_FRAGMENT);
        assert_eq!(p.bindings[0].semantic, AC_SLANG_TEX_SOURCE);

        let mut out_w = 0u32;
        let mut out_h = 0u32;
        assert_eq!(
            ac_slang_calc_pass_size(&chain, 0, 320, 240, 320, 240, 1280, 720, &mut out_w, &mut out_h),
            1
        );
        assert_eq!((out_w, out_h), (1280, 720));

        let mut uni = AcSlangPassUniforms {
            ubo_ptr: std::ptr::null(),
            ubo_len: 0,
            pcb_ptr: std::ptr::null(),
            pcb_len: 0,
        };
        assert_eq!(
            ac_slang_prepare_pass(
                &mut chain,
                0,
                1,
                7,
                320,
                240,
                320,
                240,
                1280,
                720,
                1280,
                720,
                std::ptr::null(),
                0,
                std::ptr::null(),
                0,
                std::ptr::null(),
                0,
                &mut uni,
            ),
            1
        );
        assert_eq!(uni.ubo_len, 64);
        assert!(uni.pcb_len >= 52);

        let _ = fs::remove_dir_all(&dir);
    }

    #[test]
    fn multipass_feedback_history_lut_and_param() {
        let dir = make_temp_dir("multi");
        let p0 = dir.join("pass0.slang");
        let p1 = dir.join("pass1.slang");
        let lut_path = dir.join("lut.png");
        let preset_path = dir.join("multi.slangp");

        // Write a tiny 2x2 RGBA8 PNG LUT.
        let img = image::RgbaImage::from_fn(2, 2, |x, y| {
            image::Rgba([(x * 255) as u8, (y * 255) as u8, 128, 255])
        });
        img.save(&lut_path).unwrap();

        fs::write(
            &p0,
            r#"#version 450
layout(push_constant) uniform Push {
    float BRIGHTNESS;
} params;
#pragma parameter BRIGHTNESS "Brightness" 1.0 0.0 2.0 0.1
layout(std140, set = 0, binding = 0) uniform UBO {
    mat4 MVP;
} global;
#pragma stage vertex
layout(location = 0) in vec4 Position;
layout(location = 1) in vec2 TexCoord;
layout(location = 0) out vec2 vTexCoord;
void main() {
    gl_Position = global.MVP * Position;
    vTexCoord = TexCoord;
}
#pragma stage fragment
layout(location = 0) in vec2 vTexCoord;
layout(location = 0) out vec4 FragColor;
layout(set = 0, binding = 2) uniform sampler2D Source;
layout(set = 0, binding = 3) uniform sampler2D PassFeedback0;
void main() {
    FragColor = mix(texture(Source, vTexCoord), texture(PassFeedback0, vTexCoord), 0.25) * params.BRIGHTNESS;
}
"#,
        )
        .unwrap();

        fs::write(
            &p1,
            r#"#version 450
layout(std140, set = 0, binding = 0) uniform UBO {
    mat4 MVP;
} global;
#pragma stage vertex
layout(location = 0) in vec4 Position;
layout(location = 1) in vec2 TexCoord;
layout(location = 0) out vec2 vTexCoord;
void main() {
    gl_Position = global.MVP * Position;
    vTexCoord = TexCoord;
}
#pragma stage fragment
layout(location = 0) in vec2 vTexCoord;
layout(location = 0) out vec4 FragColor;
layout(set = 0, binding = 2) uniform sampler2D Source;
layout(set = 0, binding = 3) uniform sampler2D OriginalHistory1;
layout(set = 0, binding = 4) uniform sampler2D TestLut;
void main() {
    vec4 s = texture(Source, vTexCoord);
    vec4 h = texture(OriginalHistory1, vTexCoord);
    vec4 l = texture(TestLut, vTexCoord);
    FragColor = (s + h) * 0.5 * l;
}
"#,
        )
        .unwrap();

        fs::write(
            &preset_path,
            r#"shaders = 2
shader0 = pass0.slang
alias0 = FIRST
filter_linear0 = false
scale_type0 = source
scale0 = 2.0
shader1 = pass1.slang
filter_linear1 = true
textures = TestLut
TestLut = lut.png
TestLut_linear = false
parameters = "BRIGHTNESS"
BRIGHTNESS = 1.5
"#,
        )
        .unwrap();

        let mut chain = load_preset_internal(&preset_path).expect("load multipass");
        assert_eq!(chain.passes.len(), 2);
        assert_eq!(chain.luts.len(), 1);
        assert_eq!(chain.max_history, 1);
        assert!(chain.passes[0].uses_feedback);
        assert_lowered_spv(&chain.passes[0].vert_spv, false);
        assert_lowered_spv(&chain.passes[0].frag_spv, true);
        assert_lowered_spv(&chain.passes[1].vert_spv, false);
        assert_lowered_spv(&chain.passes[1].frag_spv, true);

        let mut ow = 0u32;
        let mut oh = 0u32;
        assert_eq!(ac_slang_calc_pass_size(&chain, 0, 320, 240, 320, 240, 1280, 720, &mut ow, &mut oh), 1);
        assert_eq!((ow, oh), (640, 480));

        let mut uni = AcSlangPassUniforms {
            ubo_ptr: std::ptr::null(),
            ubo_len: 0,
            pcb_ptr: std::ptr::null(),
            pcb_len: 0,
        };
        assert_eq!(
            ac_slang_prepare_pass(
                &mut chain, 0, 0, 1, 320, 240, 320, 240, 640, 480, 1280, 720,
                std::ptr::null(), 0, std::ptr::null(), 0, std::ptr::null(), 0, &mut uni,
            ),
            1
        );
        let pcb = unsafe { std::slice::from_raw_parts(uni.pcb_ptr, uni.pcb_len) };
        let brightness = f32::from_le_bytes([pcb[0], pcb[1], pcb[2], pcb[3]]);
        assert!((brightness - 1.5).abs() < 1e-5, "expected BRIGHTNESS=1.5, got {brightness}");

        let _ = fs::remove_dir_all(&dir);
    }
}
