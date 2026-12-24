// Typed renderer check on Vulkan (no game data, no display): the native resources and frame of src/render/vulkan/
// vk_typed.hpp draw one model submission with a real generated program into an off-screen target, which is read back.
// It exercises the whole backend path (SPIR-V modules, descriptor layout and pools, pipeline creation, per-draw dynamic
// uniform ranges, vertex input with a zero attribute for read-but-absent inputs, retention) and the explicit refusals.
// Run with VK_INSTANCE_LAYERS=VK_LAYER_KHRONOS_validation to have the validation layer check every call.
#include "render/vulkan/vk_typed.hpp"
#include "vk_typed_shaders.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
using namespace outrun::render;
namespace t=outrun::render::typed;

namespace {
unsigned checks=0;
void check(bool ok,const char* what){++checks;if(!ok)throw std::runtime_error(what);}
// A catalogue line's descriptor as a material (program and model_function), so the material's key names a generated
// program; `accept` chooses the line from its alpha test, cube mask and the native vertex locations its program reads.
template<class Accept>bool catalogue_material(t::MaterialDesc& m,unsigned& cube_mask,Accept accept){
    std::ifstream in(OR2_TYPED_CATALOGUE);std::string line;
    while(std::getline(in,line)){
        if(line.empty()||line[0]=='#')continue;
        const auto bar=line.find('|');std::istringstream d(line.substr(0,bar));
        std::vector<std::string> f;for(std::string w;d>>w;)f.push_back(w);
        auto n=[](const std::string& s){return std::uint32_t(std::stoul(s,nullptr,0));};
        // FAMILY KIND v VFAMILY FUNCTION CONFIG ARCADE DSF p COUNT [5 x COUNT] MASK FIXED EXT GLOW RESTORE ARCADE a A c C
        if(f.size()<10||f[2]!="v"||f[8]!="p")continue;
        const auto count=n(f[9]);if(f.size()!=10u+5u*count+6u+4u)continue;
        const auto alpha=n(f[f.size()-3]),cube=n(f[f.size()-1]);
        m=t::MaterialDesc{};m.program=t::ProgramKind(n(f[1]));
        auto& v=m.model_function.vertex;v.family=t::AuthoredVertexFamily(n(f[3]));v.function=std::uint8_t(n(f[4]));
        v.configuration=n(f[5]);v.arcade_lighting=n(f[6])!=0u;v.double_side_fix=n(f[7])!=0u;
        auto& p=m.model_function.pixel;p.count=std::uint8_t(count);
        for(std::uint32_t k=0;k<count;++k){auto& i=p.instructions[k];const auto* o=&f[10+5*k];
            i.colour_operation=n(o[0]);i.colour_arguments=n(o[1]);i.alpha_operation=n(o[2]);i.alpha_arguments=n(o[3]);i.constant_layer=std::uint8_t(n(o[4]));}
        const auto* tail=&f[10+5*count];
        p.texture_mask=std::uint8_t(n(tail[0]));p.fixed_function=std::uint8_t(n(tail[1]));p.extended_precision=n(tail[2])!=0u;
        p.glow=n(tail[3])!=0u;p.restore_light_range=n(tail[4])!=0u;p.arcade_lighting=n(tail[5])!=0u;
        const auto key=vulkan::typed_program_variant_key(vulkan::typed_program_key(m),alpha!=0u,cube);
        std::uint32_t inputs=0;
        for(const auto& program:vulkan::typed_shaders::Programs)if(program.key==key)inputs=vulkan::typed_shaders::Stages[program.vertex].inputs;
        if(!accept(alpha,cube,inputs))continue;
        cube_mask=cube;return true;
    }
    return false;
}
}
int main(){
    try{
        vulkan::Context context(64,64,false);
        vulkan::TypedResources resources(context);
        vulkan::TypedFrame frame(context,resources,{});   // no hooks: records at once, no back buffer
        t::TargetDesc td;td.width=td.height=64u;
        const auto target=resources.create_target(td);check(target.valid(),"target created");
        // One triangle: position only (the program's other inputs take the zero attribute).
        const float positions[]{-.8f,-.8f,.5f, .8f,-.8f,.5f, 0.f,.8f,.5f};
        const std::uint16_t indices[]{0,1,2};
        t::View<std::uint8_t> frame0{reinterpret_cast<const std::uint8_t*>(positions),sizeof positions};
        t::MeshDesc md;md.vertex_frames={&frame0,1u};md.indices={reinterpret_cast<const std::uint8_t*>(indices),sizeof indices};
        md.layout.count=1;md.layout.elements[0]={t::VertexSemantic::Position,t::VertexComponent::Float,0,0,3,0};md.layout.strides[0]=12u;
        const auto mesh=resources.create_mesh(md);check(mesh.valid(),"mesh created");
        t::MaterialDesc mat;unsigned no_cube=0;
        check(catalogue_material(mat,no_cube,[](unsigned alpha,unsigned cube,std::uint32_t){return !alpha&&!cube;}),"catalogue material");
        mat.layout=md.layout;mat.raster.cull=t::Cull::None;mat.raster.depth_test=false;mat.raster.depth_write=false;
        mat.colours.diffuse=mat.colours.ambient=mat.colours.emissive={1.f,1.f,1.f,1.f};
        const auto material=resources.create_material(mat);check(material.valid(),"material created");

        auto models=std::make_shared<t::ModelSubmission>();
        t::TransformRecord transform;
        for(unsigned r=0;r<4u;++r)transform.clip[r*4u+r]=1.f;   // shader rows: clip = position
        models->transforms.push_back(transform);
        t::ColourRecord colour;colour.material.diffuse=colour.material.ambient=colour.material.emissive={1.f,1.f,1.f,1.f};
        for(auto& pair:colour.layer_colours)pair={t::Vector{1.f,1.f,1.f,1.f},t::Vector{1.f,1.f,1.f,1.f}};
        colour.final_stage_colour={1.f,1.f,1.f,1.f};
        models->colours.push_back(colour);
        t::Instance instance;instance.transform=0;instance.colour=0;models->instances.push_back(instance);
        t::Draw draw;draw.mesh=mesh;draw.material=material;draw.topology=t::Topology::Triangles;draw.index_count=3;draw.instance=0;
        models->draws.push_back(draw);

        t::PassDesc pass;pass.colour.target=target;pass.depth.target=target;pass.viewport={0,0,64,64};
        pass.clear_colour=true;pass.colour_value={.25f,.5f,.75f,1.f};pass.clear_depth=true;
        t::PassBlock block;
        check(bool(frame.begin_pass(pass,block)),"pass accepted");
        check(bool(frame.submit_models(models)),"models accepted");
        check(bool(frame.end_pass()),"pass recorded");
        // Explicit refusals: a draw past the mesh's indices, a released material.
        auto bad=std::make_shared<t::ModelSubmission>(*models);bad->draws[0].index_count=6;
        auto keep=pass;keep.clear_colour=keep.clear_depth=false;   // the later passes must not clear the drawn triangle
        check(bool(frame.begin_pass(keep,block)),"second pass accepted");
        check(frame.submit_models(bad).status==t::SubmitStatus::InvalidGeometry,"index range refused");
        frame.end_pass();
        const auto drawn=frame.stats().draws;check(drawn==1u,"one draw recorded");
        context.finish();
        const auto colour_view=resources.target_texture(target,t::TargetAspect::Colour);check(colour_view.valid(),"target view");
        const auto image=resources.texture(colour_view);check(bool(image),"target image");
        const auto pixels=context.readback(image->image);check(pixels.size()==64u*64u*4u,"readback size");
        auto at=[&](unsigned x,unsigned y){return pixels.data()+(y*64u+x)*4u;};
        const auto* corner=at(1,1);const auto* centre=at(32,32);
        if(std::getenv("OR2_TYPED_TEST_DUMP")){   // diagnostics: the distinct colours of the image
            std::vector<std::uint32_t> seen;
            for(std::size_t k=0;k<pixels.size();k+=4){std::uint32_t c;std::memcpy(&c,&pixels[k],4);
                if(std::find(seen.begin(),seen.end(),c)==seen.end()&&seen.size()<16)seen.push_back(c);}
            for(auto c:seen)std::printf("colour %08x\n",c);
        }
        check(corner[0]==0x40&&corner[1]==0x80&&corner[2]==0xbf,"outside the triangle: the clear colour");
        check(centre[0]!=corner[0]||centre[1]!=corner[1]||centre[2]!=corner[2],"inside the triangle: the program's colour");
        resources.release(material);
        auto stale=std::make_shared<t::ModelSubmission>(*models);
        check(bool(frame.begin_pass(keep,block)),"third pass accepted");
        check(frame.submit_models(stale).status==t::SubmitStatus::InvalidResource,"released material refused");
        frame.end_pass();
        context.finish();

        // A cube stage: the program of a material whose textures include a cube map (one fetch per stage, no runtime
        // choice), and the same descriptor with that stage 2D is a different key (refused when not generated).
        {
            t::MaterialDesc cm;unsigned cube=0;
            check(catalogue_material(cm,cube,[](unsigned alpha,unsigned c,std::uint32_t){return !alpha&&c!=0u;}),"catalogue cube material");
            const std::uint8_t white[4]{255,255,255,255};
            t::TextureLevel faces[6];for(unsigned f=0;f<6u;++f)faces[f]={{white,4u},1u,1u,4u,0u,f};
            t::TextureDesc cd;cd.format=t::TextureFormat::Rgba8;cd.width=cd.height=cd.levels=1u;cd.faces=6u;cd.data={faces,6u};
            const auto cube_texture=resources.create_texture(cd);check(cube_texture.valid(),"cube texture created");
            cm.layout=md.layout;cm.raster.cull=t::Cull::None;cm.raster.depth_test=cm.raster.depth_write=false;
            for(unsigned k=0;k<4u;++k)if(cube>>k&1u)cm.textures[k]=cube_texture;
            const auto cube_material=resources.create_material(cm);check(cube_material.valid(),"cube material created");
            auto cubes=std::make_shared<t::ModelSubmission>(*models);cubes->draws[0].material=cube_material;
            const auto before=frame.stats().draws;
            check(bool(frame.begin_pass(keep,block)),"cube pass accepted");
            check(bool(frame.submit_models(cubes)),"cube program found from the material's textures");
            frame.end_pass();context.finish();
            check(frame.stats().draws==before+1u,"cube draw recorded");
        }
        // Paired streams: a program reading POSITION1/NORMAL1 (next animation frame) gets stream 1 = frame k+1.
        {
            t::MaterialDesc pm;unsigned cube=0;
            check(catalogue_material(pm,cube,[](unsigned alpha,unsigned c,std::uint32_t inputs){return !alpha&&!c&&(inputs&((1u<<12)|(1u<<13)));}),
                  "catalogue paired-stream material");
            const float next[]{-.8f,-.8f,.5f, .8f,-.8f,.5f, 0.f,.8f,.5f};
            t::View<std::uint8_t> frames[2]{frame0,{reinterpret_cast<const std::uint8_t*>(next),sizeof next}};
            t::MeshDesc pd=md;pd.vertex_frames={frames,2u};
            pd.layout.count=2;pd.layout.elements[1]={t::VertexSemantic::Position,t::VertexComponent::Float,1,1,3,0};pd.layout.strides[1]=12u;
            const auto paired=resources.create_mesh(pd);check(paired.valid(),"paired mesh created");
            pm.layout=pd.layout;pm.raster.cull=t::Cull::None;pm.raster.depth_test=pm.raster.depth_write=false;
            const auto paired_material=resources.create_material(pm);check(paired_material.valid(),"paired material created");
            auto pairs=std::make_shared<t::ModelSubmission>(*models);pairs->draws[0].mesh=paired;pairs->draws[0].material=paired_material;
            pairs->instances[0].animation_frame=1;pairs->instances[0].animation_weights={.5f,.5f};
            const auto before=frame.stats().draws;
            check(bool(frame.begin_pass(keep,block)),"paired pass accepted");
            check(bool(frame.submit_models(pairs)),"paired-stream draw accepted");
            frame.end_pass();context.finish();
            check(frame.stats().draws==before+1u,"paired draw recorded");
        }
        // Resolve: the target's colour blitted into a second target, then read back.
        {
            const auto copy=resources.create_target(td);check(copy.valid(),"second target");
            t::ResolveDesc r;r.source.target=target;r.destination.target=copy;r.source_rect={0,0,64,64};r.destination_rect={0,0,64,64};
            r.filter=t::Filter::Point;
            check(bool(frame.resolve(r)),"resolve accepted");
            context.finish();
            const auto view=resources.target_texture(copy,t::TargetAspect::Colour);const auto copied=resources.texture(view);
            const auto got=context.readback(copied->image);
            check(std::memcmp(got.data()+(1u*64u+1u)*4u,corner,3)==0,"resolve copied the clear colour");
            r.destination.target=resources.back_buffer();
            // The back buffer is a valid destination (pc_appearance_transition): without a back_buffer hook the
            // operation is accepted, then dropped. Back buffer to back buffer has nothing to copy: refused.
            const auto dropped=frame.stats().dropped;
            check(bool(frame.resolve(r)),"resolve into the back buffer accepted");
            check(frame.stats().dropped==dropped+1u,"resolve into the back buffer dropped without a hook");
            r.source.target=resources.back_buffer();
            check(frame.resolve(r).status==t::SubmitStatus::InvalidResource,"back buffer to back buffer refused");
        }
        // Glare effect programs (pc_glare typed_glow): the bright pass over a uniform source, then the blur twice from the
        // same source, first with the blend constant 0 (ONE + BLENDFACTOR: the result replaces), then 1 (it adds): the
        // second result is the first doubled (saturated), which only holds when the pass's blend constant is applied.
        {
            auto effect=[](t::ProgramKind kind,std::uint8_t id){
                t::MaterialDesc d;d.program=kind;d.model_function.vertex.family=t::AuthoredVertexFamily::Fixed;d.model_function.vertex.function=id;
                auto& l=d.layout;l.count=6;
                l.elements[0]={t::VertexSemantic::ScreenPosition,t::VertexComponent::Float,0,0,4,0};
                l.elements[1]={t::VertexSemantic::Colour,t::VertexComponent::ColourBgra8,0,0,4,16};
                for(std::uint8_t k=0;k<4u;++k)l.elements[2u+k]={t::VertexSemantic::TexCoord,t::VertexComponent::Float,0,k,2,std::uint16_t(20u+8u*k)};
                l.strides[0]=std::uint32_t(sizeof(NativeSpriteVertex));
                d.raster.cull=t::Cull::None;d.raster.depth_test=d.raster.depth_write=false;
                for(auto& sm:d.samplers){sm.u=sm.v=t::Address::ClampEdge;sm.mip=t::MipFilter::None;}
                return d;
            };
            t::TargetDesc gd;gd.width=gd.height=64u;gd.has_depth=false;
            const auto source=resources.create_target(gd),bright=resources.create_target(gd),blurred=resources.create_target(gd);
            check(source.valid()&&bright.valid()&&blurred.valid(),"glow targets");
            const auto source_view=resources.target_texture(source,t::TargetAspect::Colour),blurred_view=resources.target_texture(blurred,t::TargetAspect::Colour);
            t::PassDesc fill;fill.colour.target=source;fill.clear_colour=true;fill.colour_value={.25f,.5f,.75f,1.f};
            check(bool(frame.begin_pass(fill,block)),"glow source cleared");frame.end_pass();
            const auto bright_material=resources.create_material(effect(t::ProgramKind::GlowBright,3));
            auto blur_desc=effect(t::ProgramKind::GlowBlur,4);auto& q=blur_desc.raster;
            q.blend=true;q.source_blend=t::BlendFactor::One;q.destination_blend=t::BlendFactor::Constant;
            const auto blur_material=resources.create_material(blur_desc);
            check(bright_material.valid()&&blur_material.valid(),"glow materials (generated programs 3 and 4)");
            auto quad=[](t::MaterialHandle m,t::TextureHandle tx,std::uint8_t sets){
                auto s=std::make_shared<t::SpriteSubmission>();s->family=t::Family::Glow;s->vertices.resize(4);
                for(unsigned k=0;k<4u;++k){auto& v=s->vertices[k];const float x=(k&1u)?64.f:0.f,y=(k&2u)?64.f:0.f;
                    v.position={x,y,0.f,1.f};v.colour=0xffffffffu;for(auto& uv:v.uv)uv={x/64.f,y/64.f};}
                t::SpriteDraw d;d.material=m;d.bindings.textures={tx,tx,tx,tx};d.topology=t::Topology::TriangleStrip;d.vertex_count=4;d.uv_count=sets;
                s->draws.push_back(d);return s;};
            t::PassBlock glow;glow.glow_bright_tint={.75f,.75f,.75f,1.f};glow.glow_light_direction={.5f,.5f,1.f,1.f};glow.glow_ambient_tint={.1f,.1f,.1f,0.f};
            const auto draws=frame.stats().draws;
            t::PassDesc into;into.colour.target=bright;
            check(bool(frame.begin_pass(into,glow)),"bright pass accepted");
            check(bool(frame.submit_sprites(quad(bright_material,source_view,1))),"bright quad accepted");frame.end_pass();
            into.colour.target=blurred;into.blend_constant={0.f,0.f,0.f,0.f};
            check(bool(frame.begin_pass(into,t::PassBlock{})),"blur pass (constant 0) accepted");
            check(bool(frame.submit_sprites(quad(blur_material,source_view,4))),"blur quad accepted");frame.end_pass();
            context.finish();
            const auto once=context.readback(resources.texture(blurred_view)->image);
            into.blend_constant={1.f,1.f,1.f,1.f};
            check(bool(frame.begin_pass(into,t::PassBlock{})),"blur pass (constant 1) accepted");
            check(bool(frame.submit_sprites(quad(blur_material,source_view,4))),"blur quad accepted again");frame.end_pass();
            context.finish();
            check(frame.stats().draws==draws+3u,"glow draws recorded");
            const auto twice=context.readback(resources.texture(blurred_view)->image);
            const auto* a=once.data()+(32u*64u+32u)*4u;const auto* b=twice.data()+(32u*64u+32u)*4u;
            std::printf("glow blur: once %02x%02x%02x%02x twice %02x%02x%02x%02x\n",a[0],a[1],a[2],a[3],b[0],b[1],b[2],b[3]);
            check(a[0]||a[1]||a[2],"the blur program wrote the source");
            for(unsigned k=0;k<3u;++k)check(std::abs(int(b[k])-std::min(255,2*int(a[k])))<=1,"blend constant 1 adds the destination");
            // A two-step reduction (ResolveDesc::intermediate): the uniform source through 32x32 into 16x16.
            {   t::TargetDesc md=gd;md.width=md.height=32u;const auto mid=resources.create_target(md);
                t::TargetDesc sd=gd;sd.width=sd.height=16u;const auto small=resources.create_target(sd);
                check(mid.valid()&&small.valid(),"reduction targets");
                t::ResolveDesc r;r.source.target=source;r.destination.target=small;r.intermediate.target=mid;
                check(bool(frame.resolve(r)),"two-step resolve accepted");
                r.intermediate.target=resources.back_buffer();
                check(frame.resolve(r).status==t::SubmitStatus::InvalidResource,"back buffer as the intermediate refused");
                context.finish();
                const auto got=context.readback(resources.texture(resources.target_texture(small,t::TargetAspect::Colour))->image);
                const auto* p=got.data()+(8u*16u+8u)*4u;
                check(std::abs(int(p[0])-0x40)<=1&&std::abs(int(p[1])-0x80)<=1&&std::abs(int(p[2])-0xbf)<=1,"two-step resolve keeps the uniform colour");
                // A normalized source region (the cabinet's reduction insets): one bilinear draw into the whole destination.
                t::ResolveDesc g;g.source.target=source;g.destination.target=small;g.source_region={.25f,.25f,.5f,.5f};
                check(bool(frame.resolve(g)),"region resolve accepted");
                context.finish();
                const auto region=context.readback(resources.texture(resources.target_texture(small,t::TargetAspect::Colour))->image);
                const auto* q=region.data()+(3u*16u+12u)*4u;
                check(std::abs(int(q[0])-0x40)<=1&&std::abs(int(q[1])-0x80)<=1&&std::abs(int(q[2])-0xbf)<=1,"region resolve keeps the uniform colour");
            }
            check(frame.composite_at_present(blurred_view,t::BlendFactor::One,t::BlendFactor::One).status==t::SubmitStatus::Capacity,
                  "composite_at_present: Capacity where the backend has no fused present pass");
        }
        // Particle programs (tools/switch_typed_effects.txt, pc_typed_particles.hpp): the tire marks' cascade
        // MODULATE(DIFFUSE, TEXTURE) on world vertices through the draw's transform record (clip = identity rows here).
        {
            t::MaterialDesc pm;pm.program=t::ProgramKind::Particles;
            pm.model_function.vertex.family=t::AuthoredVertexFamily::Fixed;pm.model_function.vertex.function=7;
            auto& f=pm.model_function.pixel;f.fixed_function=1;f.count=1;f.texture_mask=1;
            f.instructions[0]={4u,0x01000200u,4u,0x00000200u,0};
            auto& l=pm.layout;l.count=3;l.strides[0]=std::uint32_t(sizeof(t::ParticleVertex));
            l.elements[0]={t::VertexSemantic::Position,t::VertexComponent::Float,0,0,3,0};
            l.elements[1]={t::VertexSemantic::Colour,t::VertexComponent::ColourBgra8,0,0,4,12};
            l.elements[2]={t::VertexSemantic::TexCoord,t::VertexComponent::Float,0,0,2,16};
            pm.raster.cull=t::Cull::None;pm.raster.depth_test=pm.raster.depth_write=false;
            const auto particle_material=resources.create_material(pm);check(particle_material.valid(),"particle cascade material (generated program)");
            const std::uint8_t half[4]{0x80,0x80,0x80,0xff};t::TextureLevel level{{half,4u},1u,1u,4u,0u,0u};
            t::TextureDesc td2;td2.format=t::TextureFormat::Rgba8;td2.width=td2.height=td2.levels=1u;td2.data={&level,1u};
            const auto grey=resources.create_texture(td2);check(grey.valid(),"particle texture");
            t::TargetDesc pd;pd.width=pd.height=64u;pd.has_depth=false;const auto ptarget=resources.create_target(pd);
            auto list=std::make_shared<t::ParticleSubmission>();
            for(const auto& v:{std::array<float,2>{-1.f,-1.f},{3.f,-1.f},{-1.f,3.f}}){
                t::ParticleVertex x;x.position={v[0],v[1],.5f};x.colour=0xff40c0ffu;x.uv={0.f,0.f};list->vertices.push_back(x);}
            t::TransformRecord tr;tr.clip={1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};list->transforms.push_back(tr);
            t::ParticleDraw dr;dr.material=particle_material;dr.bindings.textures[0]=grey;dr.topology=t::Topology::Triangles;dr.vertex_count=3;dr.transform=0;
            list->draws.push_back(dr);
            t::PassDesc pp;pp.colour.target=ptarget;pp.clear_colour=true;
            check(bool(frame.begin_pass(pp,t::PassBlock{})),"particle pass accepted");
            check(bool(frame.submit_particles(list)),"particle draw accepted");frame.end_pass();
            context.finish();
            const auto got=context.readback(resources.texture(resources.target_texture(ptarget,t::TargetAspect::Colour))->image);
            const auto* q=got.data()+(32u*64u+32u)*4u;
            std::printf("particle cascade: %02x%02x%02x%02x\n",q[0],q[1],q[2],q[3]);
            // BGRA ff40c0ff = (r 0x40, g 0xc0, b 0xff) times the grey 0x80: about 0x20 0x60 0x80.
            check(std::abs(int(q[0])-0x20)<=2&&std::abs(int(q[1])-0x60)<=2&&std::abs(int(q[2])-0x80)<=2,"particle cascade = diffuse x texture");
            // Occlusion query around the same full-target triangle: every one of the 64 x 64 pixels passes.
            const auto query=resources.create_query();check(query.valid(),"query created");
            std::uint64_t pixels=0;check(!frame.query_result(query,pixels),"no answer before an issue");
            t::PassDesc qp;qp.colour.target=ptarget;
            check(bool(frame.begin_pass(qp,t::PassBlock{})),"query pass accepted");
            check(bool(frame.begin_query(query)),"query begun");
            check(bool(frame.submit_particles(list)),"query draw accepted");
            check(bool(frame.end_query()),"query ended");frame.end_pass();
            context.finish();
            // The answer is read when its recording retires: the next recording's completion here (the next frame in a game).
            check(bool(frame.begin_pass(qp,t::PassBlock{})),"next pass accepted");frame.end_pass();context.finish();
            check(frame.query_result(query,pixels),"query answered after the recording retired");
            std::printf("query: %llu pixels\n",(unsigned long long)pixels);
            check(pixels==64u*64u,"query counts the triangle's pixels");
            resources.release(query);
            // Imported target (the car reflection's stage 1): a device-made cube and depth surface as one typed target;
            // a pass into face 3 draws into the device's own image, the other faces keep their content.
            {
                auto cube_image=context.image(16u,16u,1u,6u),depth_image=context.image(16u,16u,1u,1u,context.depth_format());
                const std::vector<std::uint8_t> blue(16u*16u*4u,0u);
                for(unsigned f=0;f<6u;++f)context.upload(cube_image,f,0u,blue.data(),blue.size());
                const auto imported=resources.retain_target(cube_image,depth_image);check(imported.valid(),"cube + depth imported as a target");
                check(!resources.retain_target(depth_image,{}).valid(),"a depth image refused as colour");
                t::PassDesc fp;fp.colour={imported,0u,3u};fp.depth={imported,0u,0u};fp.viewport={0u,0u,16u,16u};
                fp.clear_colour=true;fp.clear_depth=true;fp.colour_value={0.f,0.f,0.f,1.f};
                check(bool(frame.begin_pass(fp,t::PassBlock{})),"cube face pass accepted");
                check(bool(frame.submit_particles(list)),"cube face draw accepted");frame.end_pass();
                context.finish();
                const auto face3=context.readback(cube_image,3u),face0=context.readback(cube_image,0u);
                const auto* c3=face3.data()+(8u*16u+8u)*4u;
                check(std::abs(int(c3[0])-0x20)<=2&&std::abs(int(c3[1])-0x60)<=2&&std::abs(int(c3[2])-0x80)<=2,"face 3 drawn in the device image");
                check(face0[(8u*16u+8u)*4u]==0u&&face0[(8u*16u+8u)*4u+3u]==0u,"face 0 untouched");
                resources.release(imported);
            }
        }
        std::printf("vk typed: %s, %u checks ok (centre %02x%02x%02x%02x)\n",context.device_name(),checks,centre[0],centre[1],centre[2],centre[3]);
        return 0;
    }catch(const std::exception& e){
        const std::string what=e.what();
        if(what.find("Create Vulkan instance")!=std::string::npos||what.find("No Vulkan physical device")!=std::string::npos){
            std::fprintf(stderr,"SKIP: %s\n",e.what());return 77;}
        std::fprintf(stderr,"FAIL after %u checks: %s\n",checks,e.what());return 1;
    }
}
