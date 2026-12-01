// Read-only geometry census for a conservative additional LOD experiment.
#include "pc_pmt.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <map>
#include <set>
#include <unordered_map>
#include <cstring>
#include <tuple>
#include <vector>
#include <zlib.h>
#ifdef OR2_LOD_MESHOPT_EXPERIMENT
#include "meshoptimizer.h"
#endif
using namespace outrun::assets;
namespace {
std::vector<std::uint8_t> inflate_file(const std::filesystem::path& path){
 std::ifstream input(path,std::ios::binary);std::vector<std::uint8_t> packed((std::istreambuf_iterator<char>(input)),{}),out,chunk(65536);z_stream z{};
 if(!input||packed.empty()||inflateInit(&z)!=Z_OK)throw std::runtime_error("Unreadable compressed PMT");
 z.next_in=packed.data();z.avail_in=unsigned(packed.size());int rc=Z_OK;
 while(rc==Z_OK){z.next_out=chunk.data();z.avail_out=unsigned(chunk.size());rc=inflate(&z,Z_NO_FLUSH);out.insert(out.end(),chunk.begin(),chunk.end()-z.avail_out);if(out.size()>128u*1024u*1024u)break;}
 const bool valid=rc==Z_STREAM_END&&z.avail_in==0;inflateEnd(&z);if(!valid)throw std::runtime_error("Invalid compressed PMT");return out;
}
using Edge=std::pair<unsigned,unsigned>;
Edge edge(unsigned a,unsigned b){return std::minmax(a,b);}
struct Totals {std::uint64_t meshes{},vertices{},triangles{},edges{},boundary_vertices{},nonmanifold_edges{};std::array<std::uint64_t,5> short_edges{},compatible_edges{};};
constexpr double Errors[]{.01,.025,.05,.1,.25};
#ifdef OR2_LOD_MESHOPT_EXPERIMENT
struct Simplified {std::uint64_t meshes{},input{},output{};float largest_error{};};
Simplified simplified[2];float position_error=.05f;unsigned multi_uv_skipped=0;
std::vector<std::tuple<std::uint64_t,std::uint64_t,std::string>> lod_objects;
std::map<std::string,std::pair<std::uint64_t,std::uint64_t>> lod_categories;
void simplify_probe(const PreviewMesh& mesh,const PmtView& view,const PmtObject& object){
 const PmtFormat* format=nullptr;
 for(const auto& group:object.vertex_groups){const unsigned pass=mesh.alpha_class;if(mesh.group>=group.first_material_group[pass]&&mesh.group<group.first_material_group[pass]+group.material_group_count[pass]){format=&object.formats[group.format];break;}}
 if(!format||((format->fvf>>8)&15u)>1u){++multi_uv_skipped;return;}

 if(mesh.alpha_class||mesh.indices.size()<192u||mesh.vertices.empty())return;
 const float weights[]{2,2,2,100,100,10,10,10,10};std::vector<unsigned> indices(mesh.indices.size());
 for(unsigned mode=0;mode<2;++mode){float error=0;const unsigned flags=meshopt_SimplifySparse|meshopt_SimplifyErrorAbsolute|(mode?meshopt_SimplifyLockBorder:0);
  const auto count=meshopt_simplifyWithAttributes(indices.data(),mesh.indices.data(),mesh.indices.size(),mesh.vertices[0].position.data(),mesh.vertices.size(),sizeof(PreviewVertex),mesh.vertices[0].normal.data(),sizeof(PreviewVertex),weights,9,nullptr,mesh.indices.size()/6u*3u,position_error,flags,&error);
  if(count>mesh.indices.size()||count%3u)throw std::runtime_error("Invalid simplifier output");for(std::size_t i=0;i<count;++i)if(indices[i]>=mesh.vertices.size())throw std::runtime_error("Simplifier index out of range");
  auto& totals=simplified[mode];++totals.meshes;totals.input+=mesh.indices.size()/3;totals.output+=count/3;totals.largest_error=std::max(error,totals.largest_error);
 }
}
#endif
void census(const PreviewMesh& mesh,Totals& totals,const PmtView* view=nullptr,const PmtObject* object=nullptr){
 std::vector<std::uint32_t> indices=mesh.indices;
 if(view&&object){
  const PmtFormat* format=nullptr;
  for(const auto& group:object->vertex_groups){const unsigned pass=mesh.alpha_class;if(mesh.group>=group.first_material_group[pass]&&mesh.group<group.first_material_group[pass]+group.material_group_count[pass]){format=&object->formats[group.format];break;}}
  if(format){std::unordered_map<std::string,unsigned> representatives;std::map<unsigned,unsigned> remap;
   for(auto& index:indices){const auto found=remap.find(index);if(found!=remap.end()){index=found->second;continue;}
    const auto old=index;const auto at=std::size_t(format->vertex_offsets[0])+std::size_t(index)*format->stride;view->video.require(at,format->stride);
    std::string bytes(reinterpret_cast<const char*>(view->video.data+at),format->stride);const auto [it,inserted]=representatives.emplace(std::move(bytes),index);index=it->second;remap[old]=index;
   }
  }
 }
 if(mesh.alpha_class)return;
 std::map<Edge,unsigned> edges;std::set<unsigned> used;for(std::size_t i=0;i+2<indices.size();i+=3){const auto a=indices[i],b=indices[i+1],c=indices[i+2];if(a==b||a==c||b==c)continue;++edges[edge(a,b)];++edges[edge(b,c)];++edges[edge(c,a)];used.insert(a);used.insert(b);used.insert(c);}
 std::set<unsigned> locked;for(const auto& [pair,count]:edges)if(count!=2){locked.insert(pair.first);locked.insert(pair.second);totals.nonmanifold_edges+=count>2;}
 ++totals.meshes;totals.vertices+=used.size();totals.triangles+=indices.size()/3;totals.edges+=edges.size();totals.boundary_vertices+=locked.size();
 for(const auto& [pair,count]:edges){if(count!=2||locked.count(pair.first)||locked.count(pair.second))continue;const auto& a=mesh.vertices[pair.first];const auto& b=mesh.vertices[pair.second];double squared=0,normal=0;for(unsigned k=0;k<3;++k){squared+=std::pow(double(a.position[k])-b.position[k],2);normal+=std::pow(double(a.normal[k])-b.normal[k],2);}
  const bool compatible=normal<=1e-6&&std::abs(a.uv[0]-b.uv[0])<=1e-4&&std::abs(a.uv[1]-b.uv[1])<=1e-4&&a.color==b.color;
  for(unsigned k=0;k<5;++k)if(squared<=Errors[k]*Errors[k]){++totals.short_edges[k];totals.compatible_edges[k]+=compatible;}
 }
}
}
int main(int argc,char** argv){if(argc<2||argc>3)return 2;
#ifdef OR2_LOD_MESHOPT_EXPERIMENT
 if(argc==3)position_error=std::strtof(argv[2],nullptr);
#endif
namespace fs=std::filesystem;const fs::path root=argv[1];Totals totals,welded;unsigned files=0,objects=0,unsupported=0,invalid=0;std::vector<std::pair<std::uint64_t,std::string>> largest;
 for(const auto* directory:{"Stage","Cars","BK","OBJ"})for(const auto& file:fs::recursive_directory_iterator(root/directory)){
  auto name=file.path().filename().string();for(auto& c:name)c=char(std::tolower(static_cast<unsigned char>(c)));if(!file.is_regular_file()||name.size()<7||name.substr(name.size()-7)!="_pmt.sz")continue;++files;
  try{auto data=inflate_file(file.path());auto view=inspect_pc_pmt(ByteView(data));for(unsigned object=0;object<view.objects.size();++object){++objects;try{const auto meshes=decode_static_object(view,object);const auto before=totals.triangles;
#ifdef OR2_LOD_MESHOPT_EXPERIMENT
 const auto before_in=simplified[0].input,before_out=simplified[0].output;
#endif
for(const auto& mesh:meshes){census(mesh,totals);census(mesh,welded,&view,&view.objects[object]);
#ifdef OR2_LOD_MESHOPT_EXPERIMENT
 simplify_probe(mesh,view,view.objects[object]);
#endif
}
#ifdef OR2_LOD_MESHOPT_EXPERIMENT
 const auto input=simplified[0].input-before_in,output=simplified[0].output-before_out;
 const auto category=std::string(directory)=="Cars"?(name.rfind("obj_plcar_",0)==0?"menu_cars":"race_cars"):"world";
 lod_categories[category].first+=input;lod_categories[category].second+=output;
 if(input>output)lod_objects.emplace_back(input-output,input,fs::relative(file.path(),root).generic_string()+":"+std::to_string(object));
#endif
 largest.push_back({totals.triangles-before,fs::relative(file.path(),root).generic_string()+":"+std::to_string(object)});}catch(const FormatError&){++unsupported;}}}catch(const std::exception&){++invalid;}
 }
 std::sort(largest.rbegin(),largest.rend());
 std::cout<<"{\n  \"scope\": \"Owned static opaque mesh census, not a runtime LOD or frame-cost claim. Boundary/material seams locked. Local position units; world projection and vertex shading still require validation. Compatible-edge counts impose conservative endpoint attribute bounds, not an optimal simplifier.\",\n  \"files\": "<<files<<", \"objects\": "<<objects<<", \"unsupported_objects\": "<<unsupported<<", \"invalid_or_unsupported_files\": "<<invalid<<",\n  \"meshes\": "<<totals.meshes<<", \"vertices\": "<<totals.vertices<<", \"triangles\": "<<totals.triangles<<", \"edges\": "<<totals.edges<<", \"locked_vertices\": "<<totals.boundary_vertices<<", \"nonmanifold_edges\": "<<totals.nonmanifold_edges<<",\n  \"thresholds\": [\n";
 for(unsigned k=0;k<5;++k)std::cout<<"    {\"position_error\": "<<Errors[k]<<", \"short_interior_edges\": "<<totals.short_edges[k]<<", \"strict_attribute_compatible_edges\": "<<totals.compatible_edges[k]<<"}"<<(k==4?"\n":",\n");
#ifdef OR2_LOD_MESHOPT_EXPERIMENT
 std::cerr<<"meshoptimizer v0.25 attributes, "<<position_error<<" absolute local error, 50 percent target, minimum 64 input triangles; multi-UV skipped="<<multi_uv_skipped<<"\n";
 for(const auto& [name,totals]:lod_categories)std::cerr<<"LOD category "<<name<<" input="<<totals.first<<" output="<<totals.second<<"\n";
 std::sort(lod_objects.rbegin(),lod_objects.rend());
 for(unsigned k=0;k<std::min<std::size_t>(20,lod_objects.size());++k)std::cerr<<"LOD object "<<std::get<2>(lod_objects[k])<<" input="<<std::get<1>(lod_objects[k])<<" removed="<<std::get<0>(lod_objects[k])<<"\n";
 for(unsigned mode=0;mode<2;++mode)std::cerr<<"locked_border="<<mode<<" meshes="<<simplified[mode].meshes<<" input="<<simplified[mode].input<<" output="<<simplified[mode].output<<" largest_reported_error="<<simplified[mode].largest_error<<"\n";
#endif
 std::cout<<"  ],\n  \"exact_full_stride_weld\": {\"referenced_vertices\": "<<welded.vertices<<", \"locked_vertices\": "<<welded.boundary_vertices<<", \"interior_edges_below_005\": "<<welded.short_edges[2]<<", \"interior_edges_below_025\": "<<welded.short_edges[4]<<"},\n  \"largest_opaque_objects\": [\n";for(unsigned k=0;k<std::min<std::size_t>(20,largest.size());++k)std::cout<<"    {\"source\": "<<std::quoted(largest[k].second)<<", \"triangles\": "<<largest[k].first<<"}"<<(k+1==std::min<std::size_t>(20,largest.size())?"\n":",\n");std::cout<<"  ]\n}\n";
}
