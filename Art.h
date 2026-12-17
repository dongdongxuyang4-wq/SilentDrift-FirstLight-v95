#pragma once
#include "World.h"
struct Vertex {V pos,normal,color;float material,wind;float u=0,v=0;};
struct Mesh {
    std::vector<Vertex> vertices;
    void tri(V a,V b,V c,V color,float mat=0,float wind=0){
        V n=unit(cross(b-a,c-a));
        vertices.insert(vertices.end(),{{a,n,color,mat,wind},{b,n,color,mat,wind},{c,n,color,mat,wind}});
    }
    void quad(V a,V b,V c,V d,V color,float mat=0,float wind=0){tri(a,b,c,color,mat,wind);tri(a,c,d,color,mat,wind);}
};
inline V rgb(int r,int g,int b){return {r/255.f,g/255.f,b/255.f};}
inline float postOfficeGround(float x,float z){
    const auto& post=tideStops()[0];
    return std::hypot((x-post.x)*.89f,z-post.z);
}
struct ScenicProp{V at;float size,hue;bool tree;};
// Positions are in shore coordinates; no camera enters the branch layout.
// Coordinates measured in the alpha-bounded cells of original Scenery 5.
// Heights are measured from the bottom edge. The root is not the card centre.
struct PaintedTreeFrame {float rootU,forkU,forkHeight;};
inline PaintedTreeFrame shoreTreeFrame(int cell){
    return cell==0?PaintedTreeFrame{.354f,.257f,.37f}:PaintedTreeFrame{.143f,.244f,.43f};
}
struct ShoreBough {
    V joint,elbow,tip;
    float radius;
};
inline ShoreBough shoreBough(const ScenicProp& tree,float soil,unsigned index){
    const float phase=tree.at.x*.61f+tree.at.z*.38f;
    const float angle=phase+float(index)*2.399963f;
    const V axis{std::cos(angle),0,std::sin(angle)},side{-axis.z,0,axis.x};
    const float h=tree.size;
    const V root{tree.at.x,soil,tree.at.z};
    const float level=float(index)/6.f;
    const V joint=root+V{0,h*shoreTreeFrame(tree.hue<.5f?0:1).forkHeight,0};
    const V tip=root+axis*(h*(.329f-.153f*level))+
        V{h*.046f,h*(.612f+.23f*level+.026f*std::sin(phase+float(index))),0};
    const V elbow=mix(joint,tip,.51f)+side*(h*.043f*std::cos(angle))+V{0,h*.024f,0};
    return {joint,elbow,tip,h*(.269f-.057f*level)};
}
inline constexpr float LanternGroveX=-44.5f,LanternGroveZ=25.6f;
inline const std::vector<ScenicProp>& scenery(){
    static const auto props=[] {
        std::vector<ScenicProp> result;
        for(uint32_t i=0;i<230;i++){
            uint32_t n=i*31+413;
            float x=mix(-105,105,rand01(n)),z=mix(-49,143,rand01(n+3)),y=terrain(x,z);
            if(y<WATER+.25f||postOfficeGround(x,z)<8.8f||
                std::hypot((x+15.5f)*.66f,z-63.5f)<8.f||
                (x>80&&z>29&&z<59)||
                (std::abs(x-(4+10*std::sin(z*.044f)))<4&&z<110))continue;
            float q=rand01(n+5);
            if(i<95&&std::abs(x)>15)result.push_back({{x,y,z},6.81f*mix(.36f,1.28f,q),rand01(n+4)>.68f?0.f:.86f,true});
            else result.push_back({{x,y,z},mix(.28f,2.59f,q),0,false});
        }
        result.push_back({{-17,terrain(-17,-21),-21},9.0f,0,true});
        result.push_back({{12,terrain(12,-9),-9},10.0f,.89f,true});
        result.push_back({{-18,terrain(-18,-9),-9},8.45f,0,true});
        // The staggered windbreak on the open shoulder west of the letter walk.
        const auto groveTree=[&](float x,float z,float size,float hue){
            const float y=terrain(x,z);
            if(y>WATER+.23f)result.push_back({{x,y,z},size,hue,true});
        };
        groveTree(LanternGroveX,LanternGroveZ,7.68f,.86f);
        groveTree(-48.1f,22.7f,5.9f,.03f);
        groveTree(-50.6f,28.3f,6.4f,.05f);
        groveTree(-54.7f,19.2f,5.35f,.87f);
        groveTree(-46.2f,13.7f,5.12f,.05f);
        return result;
    }();
    return props;
}
// Standing heights in metres, indexed by illustrated character style.
inline constexpr std::array<float,10> CastHeightMetres={
    1.78f, // 主角
    1.70f, // 林照夜
    1.68f, // 许知弦
    1.73f, // 沈见潮
    1.72f, // 程回音
    1.82f, // 陆砚青
    1.67f, // 苏写月
    1.76f, // 唐栖火
    1.83f, // 宁澈
    1.94f  // 通用精英
};
inline constexpr float BodyUnitsPerMetre=3.40f/1.78f;
inline constexpr float BridgeProxyHeightMetres=2.02f,ChronicleCaptainHeightMetres=1.91f;
inline constexpr V LinIdleFacing{-.60f,0,-.80f};
inline constexpr V XuIdleFacing{.81f,0,-.58643f};
inline constexpr float castHeight(float pixelsPerUnit,int style){
    return pixelsPerUnit*BodyUnitsPerMetre*CastHeightMetres[style];
}
inline float shoreTrail(float x,float z){
    if(z< -50.5f||z>115.f)return 0;
    const float trunk=4.f+10.f*std::sin(z*.044f);
    const float main=(1-smooth((std::abs(x-trunk)-.62f)/1.48f))*
        smooth((z+36.f)/4.f)*(1-smooth((z-109.f)/6.f));
    const float spurZ=-12.f+.32f*(x+8.f)+.27f*std::sin(x*.76f);
    const float spur=(1-smooth((std::abs(z-spurZ)-.36f)/1.35f))*
        smooth((x+12.f)/4.f)*(1-smooth((x-2.f)/4.f));
    const float landingOffset = std::abs(x - shoreLandingTrailCenter(z));
    const float landing = (1.f - smooth((landingOffset - .89f) / 1.08f))
                        * smooth((z + 50.5f) / 1.8f)
                        * (1.f - smooth((z + 36.f) / 5.7f));
    const float branchCenter=mix(trunk,SaltReceiverX+.26f,smooth((z-SaltReceiverZ+6.4f)/4.9f));
    const float branch=(1.f-smooth((std::abs(x-branchCenter)-.68f)/.99f))
                        *smooth((z-SaltReceiverZ+7.4f)/3.2f)*(1.f-smooth((z-SaltReceiverZ-.22f)/3.2f));
    return std::max({main,spur,landing,branch,saltReceiverTerrace(x,z)*.74f,
                     shoreRadioPathMask(x,z)});
}
inline V greenGround(float x,float z,float y,V n){
    const float broad=.5f+.5f*noise(x*.12f,z*.092f);
    const float variation=sat(.34f+.46f*broad+.24f*noise(x*.78f,z*.73f));
    const float coast=smooth((24.f+y*.17f-x)*.042f);
    V field=mix(mix(rgb(83,128,115),rgb(125,148,97),coast),
                mix(rgb(130,167,136),rgb(170,172,106),coast),variation);
    const float slope=smooth((.88f-n.y)*3.25f);
    field=mix(field,mix(rgb(106,103,124),rgb(193,176,152),variation),slope*.85f);
    if(z>-51.f&&z< -26.f){
        float scree=0.f;
        for(const auto& bluff:ShoreLandingBluffs){
            const float dx=(x-bluff.x)/bluff.halfWidth,dz=(z-bluff.z)/bluff.halfDepth;
            const float radius=dx*dx+dz*dz;
            scree=std::max(scree,smooth((radius-.25f)/.35f)*(1.f-smooth((radius-.66f)/1.05f)));
        }
        field=mix(field,mix(rgb(104,114,88),rgb(184,164,116),variation),scree*.78f);
    }
    const float path=shoreTrail(x,z);
    field=mix(field,mix(rgb(145,117,99),rgb(193,162,121),variation),path*.89f);
    const float clearing=1-smooth((postOfficeGround(x,z)-4.5f)/2.7f);
    field=mix(field,mix(rgb(159,148,120),rgb(207,187,143),variation),clearing*.86f);
    const float wellFloor=1-smooth((std::hypot((x+15.5f)*.60f,z-63.5f)-4.f)/3.7f);
    field=mix(field,mix(rgb(135,131,148),rgb(187,166,151),variation),wellFloor*.84f);
    field=mix(rgb(165,190,153),field,smooth((y-WATER)/2.2f));
    if(y<WATER-.08f)field=mix(rgb(60,117,108),field,smooth((y-WATER+1.4f)/1.4f));
    if(x>78.f&&z>28.f&&z<61.f){
        const float spread=smooth((x-78.f)/9.f)*smooth((z-28.f)/8.f)*smooth((61.f-z)/8.f);
        const V chalk=mix(rgb(98,121,133),rgb(184,182,153),variation);
        const V dark=mix(rgb(78,117,119),rgb(126,155,133),variation);
        field=mix(field,mix(dark,chalk,.54f+.36f*slope),spread*.94f);
    }
    if(x< -105){
        const V grass=mix(rgb(102,132,124),rgb(164,177,137),variation);
        const V chalk=mix(rgb(117,124,148),rgb(207,194,167),variation);
        const V strait=mix(mix(rgb(74,113,132),grass,smooth((y-WATER)/2.1f)),chalk,slope*.78f);
        field=mix(field,strait,smooth((-105-x)/9.f));
    }
    return field;
}
inline void land(Mesh&);
inline void flora(Mesh&);

// The beacon centres are sampled on the rendered triangle grid once, not
// interpolated from the player camera or the analytic terrain function.
inline const std::array<V,3>& saltTrailLanterns(){
    static const auto positions=[](){
        std::array<V,3> result{};
        constexpr std::array<float,3> depth{-46.f,-38.3f,-31.7f};
        const auto& grid=shoreSurfaceGrid();
        for(size_t k=0;k<depth.size();++k){
            const float z=depth[k],x=shoreLandingTrailCenter(z)+(k==1?-1.86f:1.90f);
            result[k]={x,grid.height(x,z)+1.02f,z};
        }
        return result;
    }();
    return positions;
}

inline void shoreLandingArt(Mesh& mesh) {
    constexpr int Sides = 17;
    constexpr std::array<float, 7> Heights{0.f, .19f, .29f, .42f, .60f, .79f, 1.f};
    constexpr std::array<float, 7> Widths{1.f, .99f, .91f, .93f, .74f, .65f, .46f};
    const std::array<V, 6> faces{
        rgb(93, 105, 102), rgb(113, 116, 110), rgb(127, 129, 120),
        rgb(107, 113, 111), rgb(118, 124, 120), rgb(130, 133, 123)
    };

    const auto rockFace=[&](V a,V b,V c,V paint){
        mesh.tri(a,b,c,paint,17.f);
        for(size_t i=mesh.vertices.size()-3;i<mesh.vertices.size();++i){
            auto& v=mesh.vertices[i];
            v.u=std::max(0.f,v.pos.y-terrain(v.pos.x,v.pos.z));
        }
    };
    const size_t svFaceStart=mesh.vertices.size();
    for (const auto& bluff : ShoreLandingBluffs) {
        std::array<std::array<V, Sides>, Heights.size()> rings{};
        const float ground = terrain(bluff.x, bluff.z);
        for (size_t level = 0; level < Heights.size(); ++level) {
            const float height = Heights[level];
            for (int side = 0; side < Sides; ++side) {
                const unsigned key = bluff.seed + static_cast<unsigned>(side) * 113u;
                const unsigned stone = key + static_cast<unsigned>(level) * 427u;
                const float angle = side * (6.2831853f / Sides) + (rand01(key) - .5f) * .17f;
                const float stride = Widths[level] * (.74f + .22f * rand01(key + 7u));
                const float fracture = (rand01(stone + 9u) - .47f) * .20f * height;
                const float x = bluff.x + std::cos(angle) * bluff.halfWidth * (stride + fracture)
                              + bluff.lean * height;
                const float z = bluff.z + std::sin(angle) * bluff.halfDepth * (stride + fracture)
                              + bluff.halfDepth * .26f * height;
                const float terrainEdge = terrain(x, z) - .29f;
                const float tilt = .11f * (x - bluff.x) + .16f * (z - bluff.z);
                const float contour = (rand01(key + 17u) - .58f) * height * bluff.rise * .35f;
                const float displacement = (rand01(stone + 25u) - .5f) * height * .26f;
                const float bed = ground + bluff.rise * height + tilt + contour + displacement;
                rings[level][side] = {x, mix(terrainEdge, bed, smooth(height * 3.8f)), z};
            }
        }
        for (size_t level = 1; level < rings.size(); ++level) {
            for (int side = 0; side < Sides; ++side) {
                const int next = (side + 1) % Sides;
                const unsigned key = bluff.seed + static_cast<unsigned>(side) * 83u +
                                     static_cast<unsigned>(level) * 127u;
                const V color = mix(faces[level - 1], rgb(151, 137, 116), rand01(key) * .42f);
                const V seam = mix(color, rgb(68, 87, 89), rand01(key + 3u) * .23f);
                const V a = rings[level - 1][side], b = rings[level][side];
                const V c = rings[level][next], e = rings[level - 1][next];
                // Use one tessellated surface per stratum. Displacement fades
                // at all four boundaries so adjacent slabs share their edges.
                const float relief=level==1?.035f:std::min(.24f,length(e-a)*.16f)*(.46f+.54f*rand01(key+79u));
                const auto radial=[&](V point){
                    return unit(V{point.x-bluff.x-bluff.lean*Heights[level],0,
                                  point.z-bluff.z-bluff.halfDepth*.26f*Heights[level]});
                };
                const auto surfacePoint=[&](float u,float v){
                    const V p=mix(mix(a,e,u),mix(b,c,u),v);
                    const float shoulder=16.f*u*(1.f-u)*v*(1.f-v)*(.62f+.62f*v);
                    return p+radial(p)*(relief*shoulder);
                };
                constexpr int cuts=4;
                std::array<std::array<Vertex,cuts+1>,cuts+1> faceGrid{};
                for(int y=0;y<=cuts;++y)for(int x=0;x<=cuts;++x){
                    const float u=float(x)/cuts,v=float(y)/cuts;
                    const V p=surfacePoint(u,v);
                    const V up=surfacePoint(u,v+.012f)-surfacePoint(u,v-.012f);
                    const V along=surfacePoint(u+.012f,v)-surfacePoint(u-.012f,v);
                    const V plane=unit(cross(up,along));
                    const V outward=radial(p);
                    const V worn=unit(mix(plane,unit(outward+V{0,.28f,0}),.44f));
                    const V tint=mix(seam,color,.27f+.67f*v);
                    faceGrid[y][x]={p,worn,tint,17.f,0.f,std::max(0.f,p.y-terrain(p.x,p.z)),0.f};
                }
                for(int y=0;y<cuts;++y)for(int x=0;x<cuts;++x){
                    const auto& lower=faceGrid[y];const auto& upper=faceGrid[y+1];
                    mesh.vertices.insert(mesh.vertices.end(),{lower[x],upper[x],upper[x+1],
                                                              lower[x],upper[x+1],lower[x+1]});
                }
            }
        }
        const auto& rim = rings.back();
        const V crest{bluff.x + bluff.lean, ground + bluff.rise - .19f,
                      bluff.z + bluff.halfDepth * .26f};
        for (int side = 0; side < Sides; ++side) {
            const V color = mix(rgb(109, 123, 116), rgb(149, 141, 122),
                                rand01(bluff.seed + static_cast<unsigned>(side) * 19u));
            rockFace(crest,rim[(side + 1)%Sides],rim[side],color);
        }
    }

    for(size_t svFace=svFaceStart;svFace<mesh.vertices.size();++svFace)mesh.vertices[svFace].material=87.f;
    const auto& lampSurface=shoreSurfaceGrid();
    for(const auto& light:saltTrailLanterns()){
        const float x=light.x,z=light.z,ground=light.y-1.02f;
        const V blue=rgb(51,77,83),rim=rgb(116,148,137),brass=rgb(186,136,80);
        const auto collar=[&](float bottom,float top,float radius,float neck,V paint,float material=18.f){
            const auto point=[&](int index,float y,float r){
                const float angle=(index+.5f)*PI*.25f;
                V p{x+std::cos(angle)*r,ground+y,z+std::sin(angle)*r};
                // Keep the lantern level and bury the skirt on the downhill side.
                if(y<0.f)p.y=std::min(p.y,lampSurface.height(p.x,p.z)-.06f);
                return p;
            };
            for(int i=0;i<8;++i){
                const V a=point(i,bottom,radius),b=point(i,top,neck);
                const V c=point(i+1,top,neck),e=point(i+1,bottom,radius);
                mesh.quad(a,b,c,e,paint*(.92f+.08f*std::cos(i*PI*.25f)),material);
            }
        };
        // Salt-worn socket, bronze ferrules and an octagonal mast.
        collar(-.30f,.065f,.34f,.31f,rgb(101,110,105),0.f);
        collar(.065f,.135f,.31f,.246f,rgb(164,158,133),0.f);
        collar(.135f,.173f,.246f,.217f,blue);
        collar(.173f,.212f,.217f,.14f,brass);
        collar(.212f,.258f,.14f,.14f,rim);
        collar(.258f,.688f,.119f,.078f,blue);
        collar(.688f,.724f,.092f,.10f,brass);
        collar(.724f,.772f,.10f,.126f,rim);
        collar(.772f,.835f,.126f,.225f,blue);
        collar(.835f,.865f,.225f,.225f,brass);
        collar(.865f,.89f,.225f,.157f,blue);
        // Split optical drum. Ring edges have their own faces at grazing angles.
        const V glass=rgb(253,181,88),core=rgb(255,213,142);
        collar(.89f,.922f,.157f,.173f,glass,2.f);
        collar(.922f,.94f,.173f,.164f,brass);
        collar(.94f,1.068f,.164f,.178f,core,2.f);
        collar(1.068f,1.082f,.178f,.171f,brass);
        collar(1.082f,1.15f,.171f,.162f,glass,2.f);
        // Four load-bearing rails with a bent shoulder under the rain hood.
        for(int j=0;j<4;++j){
            const float angle=PI*(.5f*j+.125f);
            const V radial{std::cos(angle),0,std::sin(angle)};
            const V around=V{-radial.z,0,radial.x}*.015f;
            const auto stave=[&](float low,float high,float r0,float r1,V coat){
                const V base=V{x,ground+low,z}+radial*r0;
                const V top=V{x,ground+high,z}+radial*r1;
                const V inset=radial*.027f;
                mesh.quad(base-around,top-around,top+around,base+around,coat,18.f);
                mesh.quad(base+around-inset,top+around-inset,top-around-inset,base-around-inset,coat*.68f,18.f);
                mesh.quad(base+around,top+around,top+around-inset,base+around-inset,rim,18.f);
                mesh.quad(base-around-inset,top-around-inset,top-around,base-around,blue,18.f);
            };
            stave(.863f,.932f,.205f,.222f,blue);
            stave(.932f,1.092f,.222f,.222f,rim);
            stave(1.092f,1.169f,.222f,.249f,blue);
            stave(.244f,.324f,.155f,.118f,brass);
        }
        collar(1.15f,1.168f,.162f,.276f,blue);
        collar(1.168f,1.194f,.276f,.276f,brass);
        collar(1.194f,1.287f,.276f,.125f,rgb(54,101,104));
        collar(1.287f,1.304f,.125f,.09f,rim);
        collar(1.304f,1.344f,.09f,.078f,blue);
        collar(1.344f,1.377f,.108f,.05f,brass);
        collar(1.377f,1.389f,.05f,0.f,rim);
    }
}

inline void groundShoreTrees(Mesh& m){
    // Bake the diffuse canopy shadow into the terrain, so the painted
    // crown can turn towards the lens without rotating the shadow or roots.
    const size_t terrainEnd=m.vertices.size();
    unsigned seed=810u;
    for(const ScenicProp& prop:scenery()){
        if(!prop.tree)continue;
        seed+=277u;
        const float radius=prop.size*.47f;
        const V centre=prop.at+V{radius*.38f,0,-radius*.36f};
        for(size_t i=0;i<terrainEnd;++i){
            Vertex& vertex=m.vertices[i];
            if(vertex.material!=15.f)continue;
            const V offset=vertex.pos-centre;
            const float r2=(offset.x*offset.x+1.32f*offset.z*offset.z)/(radius*radius);
            if(r2>=1.36f)continue;
            const float dapple=noise(vertex.pos.x*1.54f,vertex.pos.z*1.34f);
            const float cover=smooth((1.24f-r2+.23f*dapple)*1.28f);
            const float root=smooth(1.f-horizontal(vertex.pos,prop.at)/(radius*.45f));
            const V cool{vertex.color.x*.64f,vertex.color.y*.78f,vertex.color.z*.91f};
            vertex.color=mix(vertex.color,cool,cover)*(.99f-.21f*root);
        }
        const auto& surfaceGrid=shoreSurfaceGrid();
        const V bark=prop.hue<.5f?rgb(88,80,66):rgb(91,73,57);
        for(unsigned j=0;j<6;++j){
            const unsigned key=seed+j*19u;
            const float angle=(j+rand01(key)*.62f)*2.f*PI/6.f;
            const V axis{std::cos(angle),0,std::sin(angle)},side{-axis.z,0,axis.x};
            const float reach=prop.size*mix(.114f,.224f,rand01(key+1));
            const float knuckle=.27f+.32f*rand01(key+5);
            const float spread=.019f+.017f*rand01(key+6);
            const float bend=(rand01(key+2)-.5f)*.52f;
            const V heartwood=mix(bark,rgb(157,121,84),.31f+.29f*rand01(key+3));
            // Every cross section shares its boundary vertices. The first and
            // last sections and the lateral edges all terminate inside soil.
            std::array<std::array<Vertex,7>,13> skin{};
            for(int k=0;k<=12;++k){
                const float t=k/12.f,fade=1.f-t;
                const float bulge=1.f-smooth(std::abs(t-knuckle)/.24f);
                const float sweep=std::sin(t*PI)*bend+.035f*std::sin(t*PI*2.f+knuckle)*t;
                const V centreline=prop.at+axis*(t*reach)+side*(reach*sweep);
                const float width=prop.size*(spread*fade*(1.f+.29f*bulge)+.0009f);
                for(int jx=0;jx<7;++jx){
                    const float across=(jx-3)/3.f;
                    V p=centreline+side*(across*width);
                    const float section=std::max(0.f,1.f-across*across);
                    const float rise=prop.size*fade*(.021f*fade+.008f*bulge+.004f)*smooth(t/.20f);
                    const float furrow=.95f+.05f*std::cos(across*7.f+t*3.4f);
                    p.y=surfaceGrid.height(p.x,p.z)+rise*section*furrow-.018f-.031f*across*across;
                    const float moss=smooth((t-.31f)/.62f)*(.28f+.48f*rand01(key+7));
                    const V tone=mix(heartwood*(.83f+.24f*section),rgb(116,129,72),moss);
                    skin[k][jx]={p,{0,1,0},tone,68.f,0.f,across,t};
                }
            }
            for(int k=0;k<=12;++k)for(int jx=0;jx<7;++jx){
                const V widthDir=skin[k][std::min(jx+1,6)].pos-skin[k][std::max(jx-1,0)].pos;
                const V tangent=skin[std::min(k+1,12)][jx].pos-skin[std::max(k-1,0)][jx].pos;
                const V slopeNormal=cross(widthDir,tangent);
                skin[k][jx].normal=unit(slopeNormal*(1.f/std::max(.0000001f,length(slopeNormal)))+V{0,.14f,0});
                if(k&&jx)m.vertices.insert(m.vertices.end(),{
                    skin[k-1][jx-1],skin[k-1][jx],skin[k][jx],skin[k-1][jx-1],skin[k][jx],skin[k][jx-1]});
            }
        }
        // Fallen leaves bridge the contact line between painted roots and soil.
        for(unsigned i=0;i<72;++i){
            const unsigned leaf=seed*79u+i*13u;
            const float angle=rand01(leaf)*2.f*PI;
            const float reach=radius*(.11f+.77f*rand01(leaf+1));
            const V centreLeaf=prop.at+V{std::cos(angle)*reach,0,std::sin(angle)*reach*.79f};
            if(shoreTrail(centreLeaf.x,centreLeaf.z)>.51f)continue;
            const float turn=rand01(leaf+2)*2.f*PI;
            const V axis{std::cos(turn),0,std::sin(turn)},side{-axis.z,0,axis.x};
            const float extent=.047f+.078f*rand01(leaf+3);
            const auto onGround=[&](V p,float lift){return V{p.x,surfaceGrid.height(p.x,p.z)+lift,p.z};};
            // Fold the two sides along a raised vein. Every point follows the
            // actual triangle below it, so the tips follow the hillside too.
            const float curl=.007f+.012f*rand01(leaf+5);
            const float broad=.29f+.21f*rand01(leaf+6);
            const V tip=onGround(centreLeaf+axis*extent+side*(extent*.105f),.012f+curl);
            const V stem=onGround(centreLeaf-axis*extent,.011f);
            const V vein=onGround(centreLeaf-axis*(extent*.12f),.025f+curl*.72f);
            const V lowerL=onGround(centreLeaf-axis*(extent*.42f)+side*(extent*broad*.86f),.015f);
            const V upperL=onGround(centreLeaf+axis*(extent*.24f)+side*(extent*broad),.018f+curl*.42f);
            const V lowerR=onGround(centreLeaf-axis*(extent*.31f)-side*(extent*broad),.012f);
            const V upperR=onGround(centreLeaf+axis*(extent*.33f)-side*(extent*broad*.78f),.017f);
            const V hue=prop.hue>.5f?mix(rgb(154,91,43),rgb(241,186,65),rand01(leaf+4)):
                mix(rgb(102,119,68),rgb(202,184,92),rand01(leaf+4));
            m.tri(stem,lowerL,vein,hue*.91f,0.f);
            m.tri(vein,lowerL,upperL,hue,0.f);
            m.tri(vein,upperL,tip,hue*1.09f,0.f);
            m.tri(stem,vein,lowerR,hue*.77f,0.f);
            m.tri(lowerR,vein,upperR,hue*.84f,0.f);
            m.tri(upperR,vein,tip,hue*.96f,0.f);
        }
    }
}
// Both tide lanterns use their original interaction centre. The lower gallery
// is an open, four-way passage. Each pier descends to the actual shore grid.
inline Mesh makeTideLantern(V centre){
    Mesh mesh;
    constexpr int facets=24;
    const V salt=rgb(228,211,174),shell=rgb(244,231,192),shadow=rgb(103,101,94);
    const V brass=rgb(211,154,78),edge=rgb(248,197,108),bronze=rgb(96,64,48);
    const V teal=rgb(40,105,104),deep=rgb(31,58,67),slate=rgb(76,89,88);
    const auto& grid=shoreSurfaceGrid();
    const float base=std::max(centre.y,grid.height(centre.x,centre.z));
    const auto position=[&](float angle,float radius,float height){
        return V{centre.x+radius*std::cos(angle),base+height,centre.z+radius*std::sin(angle)};
    };
    const auto panel=[&](float a,float b,float lo,float hi,float r0,float r1,V color,float mat){
        mesh.quad(position(a,r0,lo),position(a,r1,hi),position(b,r1,hi),position(b,r0,lo),color,mat);
    };
    const auto ring=[&](float lo,float hi,float r0,float r1,V color,float mat){
        for(int i=0;i<facets;++i){
            const float a=2*PI*i/facets,b=2*PI*(i+1)/facets;
            panel(a,b,lo,hi,r0,r1,color,mat);
        }
    };
    const auto lip=[&](float h,float thick,float inner,float radius,V color){
        ring(h,h,inner,radius,color*.64f,0);
        ring(h,h+thick*.78f,radius,radius,color,0);
        ring(h+thick*.78f,h+thick,radius,radius-.023f,color*1.08f,0);
        ring(h+thick,h+thick,radius-.023f,inner,color*1.10f,0);
    };
    const auto pier=[&](float angle,float dist,float lo,float hi,float halfWidth,float halfDepth,V color,float mat){
        const V c=position(angle,dist,lo);
        const V u{-std::sin(angle)*halfWidth,0,std::cos(angle)*halfWidth};
        const V n{std::cos(angle)*halfDepth,0,std::sin(angle)*halfDepth};
        const V v{0,hi-lo,0};
        const V p=c+n-u,q=c+n+u,r=c-n+u,s=c-n-u;
        mesh.quad(p,p+v,q+v,q,color,mat);
        mesh.quad(q,q+v,r+v,r,color*.89f,mat);
        mesh.quad(r,r+v,s+v,s,color*.69f,mat);
        mesh.quad(s,s+v,p+v,p,color*.84f,mat);
        mesh.quad(p+v,s+v,r+v,q+v,color*1.04f,mat);
        mesh.quad(p,q,r,s,color*.65f,mat);
    };
    // Salt-stained plinths, individual limestone courses and copper tie bands.
    for(int i=0;i<4;++i){
        const float a=(i+.5f)*PI*.5f;
        const V foot=position(a,1.11f,0);
        float start=base;
        for(float dx:{-.46f,.46f})for(float dz:{-.46f,.46f})
            start=std::min(start,grid.height(foot.x+dx,foot.z+dz));
        start-=base+.17f;
        pier(a,1.11f,start,.24f,.345f,.36f,slate,26);
        pier(a,1.11f,.235f,.325f,.332f,.32f,salt,26);
        pier(a,1.11f,.32f,2.85f,.238f,.244f,shadow,0);
        for(int row=0;row<7;++row){
            const float low=.325f+row*.35f;
            pier(a,1.11f,low,low+.339f,.255f,.259f,mix(salt,shell,rand01(301u+row*17u+i)),26);
        }
        for(float y:{.39f,2.27f,2.70f}){
            pier(a,1.11f,y,y+.109f,.276f,.28f,teal,0);
            pier(a,1.11f,y+.091f,y+.116f,.281f,.285f,brass,0);
        }
        pier(a,1.376f,.51f,2.27f,.060f,.012f,teal,0);
        pier(a,1.393f,.51f,2.27f,.012f,.008f,brass,0);
        // Wedge stones over each entry, with visible radial intrados.
        const float axis=i*PI*.5f;
        const V along{-std::sin(axis),0,std::cos(axis)};
        const auto arch=[&](float t,float radius,float depth){
            return position(axis,depth,2.10f+radius*std::sin(t))+along*(radius*std::cos(t));
        };
        for(int j=0;j<11;++j){
            const float t=PI*j/11+.005f,u=PI*(j+1)/11-.005f;
            const float ro=j==5?.843f:.79f;
            const V color=j==5?brass:mix(salt,shell,rand01(121u+j*7u));
            mesh.quad(arch(t,.588f,1.055f),arch(t,ro,1.055f),arch(u,ro,1.055f),arch(u,.588f,1.055f),color,26);
            mesh.quad(arch(u,.588f,.611f),arch(u,ro,.611f),arch(t,ro,.611f),arch(t,.588f,.611f),shadow,26);
            mesh.quad(arch(t,.588f,.611f),arch(t,.588f,1.055f),arch(u,.588f,1.055f),arch(u,.588f,.611f),shadow,26);
            mesh.quad(arch(t,ro,1.055f),arch(t,ro,.611f),arch(u,ro,.611f),arch(u,ro,1.055f),color,26);
            for(float end:{t,u})mesh.quad(arch(end,.588f,.611f),arch(end,ro,.611f),
                                        arch(end,ro,1.055f),arch(end,.588f,1.055f),shadow,26);
        }
    }
    ring(2.735f,2.735f,.002f,1.405f,shadow,0);
    lip(2.728f,.134f,1.16f,1.423f,teal);
    lip(2.86f,.056f,1.19f,1.399f,brass);
    ring(2.90f,4.52f,1.31f,.963f,shadow,0);
    for(int row=0;row<6;++row){
        const float y=2.90f+row*.269f;
        for(int j=0;j<16;++j){
            const float a=2*PI*(j+.5f*(row%2))/16;
            const float r=1.328f-.0576f*row;
            panel(a+.004f,a+PI/8-.004f,y,y+.259f,r,r-.055f,
                  mix(salt,shell,rand01(467u+row*89u+j)),26);
        }
    }
    for(int j=0;j<8;++j){
        const float a=j*PI*.25f;
        panel(a-.112f,a+.112f,3.29f,4.014f,1.264f,1.11f,bronze,0);
        panel(a-.077f,a+.077f,3.36f,3.966f,1.265f,1.133f,deep,0);
        panel(a-.045f,a+.045f,3.39f,3.919f,1.267f,1.151f,rgb(244,173,85),29);
        pier(a,1.265f,3.243f,3.322f,.194f,.108f,brass,0);
        pier(a,1.066f,4.139f,4.57f,.078f,.101f,bronze,0);
        pier(a,1.216f,4.323f,4.58f,.088f,.095f,bronze,0);
        pier(a,1.379f,4.447f,4.58f,.098f,.087f,brass,0);
    }
    lip(4.109f,.10f,1.004f,1.109f,teal);
    lip(4.202f,.038f,1.015f,1.127f,brass);
    ring(4.49f,4.581f,.983f,1.525f,bronze,0);
    lip(4.573f,.126f,.003f,1.565f,deep);
    lip(4.63f,.041f,1.525f,1.578f,edge);
    for(int j=0;j<24;++j){
        const float a=2*PI*j/24;
        pier(a,1.47f,4.68f,5.154f,.024f,.031f,j%3?teal:bronze,0);
        if(j%3==0)pier(a,1.47f,5.146f,5.242f,.049f,.051f,edge,0);
    }
    lip(4.81f,.038f,1.442f,1.511f,teal);
    lip(5.118f,.051f,1.426f,1.522f,brass);
    lip(4.688f,.147f,.568f,.908f,bronze);
    ring(4.807f,5.731f,.706f,.706f,rgb(251,172,68),29);
    for(int j=0;j<12;++j){
        const float a=2*PI*j/12;
        pier(a,.767f,4.8f,5.773f,.042f,.073f,deep,0);
        pier(a,.846f,4.81f,5.76f,.013f,.008f,brass,0);
    }
    for(float y:{4.85f,5.28f,5.61f})lip(y,.045f,.692f,.793f,bronze);
    lip(5.705f,.122f,.026f,1.013f,bronze);
    ring(5.765f,5.738f,.89f,1.343f,deep,0);
    lip(5.724f,.08f,1.23f,1.367f,brass);
    // Curved standing-seam roof, folded eaves and ceramic cap.
    constexpr float profile[][2]={{5.797f,1.351f},{5.864f,1.038f},{6.003f,.703f},
                                  {6.198f,.414f},{6.382f,.246f},{6.457f,.119f}};
    for(int k=0;k<5;++k){
        const float lo=profile[k][0],hi=profile[k+1][0],r0=profile[k][1],r1=profile[k+1][1];
        for(int j=0;j<24;++j){
            const float a=PI*j/12;
            panel(a,a+PI/12,lo,hi,r0,r1,mix(deep,teal,.46f+.41f*rand01(791u+j)),30);
            if(j%2==0)panel(a-.017f,a+.017f,lo+.007f,hi+.007f,r0+.009f,r1+.009f,brass,0);
        }
    }
    lip(6.394f,.074f,.058f,.227f,brass);
    ring(6.46f,6.586f,.086f,.149f,teal,0);
    ring(6.586f,6.816f,.149f,.002f,edge,0);
    // Preserve ground contact while allowing a full 3.4-unit figure through the arch.
    for(auto& v:mesh.vertices){
        const float h=v.pos.y-base;
        v.pos.y+=.96f*sat((h-.51f)/1.68f);
    }
    return mesh;
}
// Saltglass signal lamps. The footings are buried up to the lowest
// nearby triangle and the sill stays level on either side of a slope.
inline Mesh makeBeaconPathLights(){
    Mesh mesh;
    const Stop& beacon=shoreStops()[4];
    const V origin{beacon.x,floorAt(2,beacon.x,beacon.z),beacon.z};
    const V iron=rgb(36,61,68),patina=rgb(48,106,104),gold=rgb(208,153,79);
    const V slate=rgb(99,111,108),limestone=rgb(211,197,161),glass=rgb(103,150,150);
    const auto& grid=shoreSurfaceGrid();
    for(int i=0;i<3;++i){
        const V at=shoreBeaconLantern(origin,i);
        const float y0=grid.height(at.x,at.z);
        float low=y0;
        for(float x:{-.24f,.24f})for(float z:{-.24f,.24f})
            low=std::min(low,grid.height(at.x+x,at.z+z));
        const auto point=[&](float a,float radius,float h){
            return V{at.x+radius*std::cos(a),y0+h,at.z+radius*std::sin(a)};
        };
        const auto band=[&](float bottom,float top,float r0,float r1,V color,float material=0.f){
            for(int k=0;k<8;++k){
                const float a=PI*k*.25f,b=PI*(k+1)*.25f;
                mesh.quad(point(a,r0,bottom),point(a,r1,top),point(b,r1,top),point(b,r0,bottom),color,material);
            }
        };
        band(low-y0-.12f,.102f,.238f,.238f,slate,26);
        band(.102f,.16f,.238f,.17f,limestone,26);
        band(.16f,.212f,.17f,.139f,iron);
        band(.212f,.262f,.139f,.099f,gold);
        band(.262f,1.17f,.099f,.060f,iron);
        // Close the octagonal sockets. The angled stays land on the original
        // stone cap, within the footprint of the three approach lanterns.
        band(low-y0-.12f,low-y0-.12f,.001f,.238f,iron);
        band(.378f,.405f,.101f,.101f,patina);
        band(.405f,.419f,.101f,.093f,gold);
        for(int j=0;j<4;++j){
            const float angle=(j+.5f)*PI*.5f;
            const V a=point(angle-.083f,.161f,.142f),b=point(angle+.083f,.161f,.142f);
            const V c=point(angle+.117f,.098f,.399f),d=point(angle-.117f,.098f,.399f);
            const V inset{-.024f*std::cos(angle),0,-.024f*std::sin(angle)};
            mesh.quad(a,b,c,d,patina);
            mesh.quad(a,d,d+inset,a+inset,iron);
            mesh.quad(b,b+inset,c+inset,c,gold);
            mesh.quad(a+inset,d+inset,c+inset,b+inset,iron);
        }
        band(1.17f,1.237f,.06f,.135f,patina);
        band(1.237f,1.29f,.135f,.215f,gold);
        band(1.29f,1.33f,.215f,.201f,iron);
        band(1.33f,1.33f,.201f,.156f,patina);
        band(1.33f,1.64f,.158f,.184f,glass,31.f+i);
        for(int j=0;j<8;++j){
            const float a=PI*j*.25f;
            const V b=point(a-.063f,.164f,1.326f),c=point(a-.063f,.194f,1.648f);
            const V d=point(a+.063f,.194f,1.648f),e=point(a+.063f,.164f,1.326f);
            const V inset{-.017f*std::cos(a),0,-.017f*std::sin(a)};
            mesh.quad(b,c,d,e,iron);
            mesh.quad(b+inset,c+inset,c,b,patina);
            mesh.quad(e,d,d+inset,e+inset,gold);
        }
        band(1.64f,1.656f,.186f,.262f,iron);
        band(1.656f,1.682f,.262f,.262f,gold);
        band(1.682f,1.758f,.262f,.118f,patina);
        band(1.758f,1.839f,.118f,.035f,iron);
        band(1.839f,1.90f,.044f,.001f,gold);
    }
    return mesh;
}
inline constexpr V wellRimLocations[]{
    {-25,0,61},{-23,0,68.5f},{-19,0,70.3f},{-12,0,70},{-6,0,68.3f},{-10,0,59.5f}
};
struct CoastalStrandProp{float x,z,height;int cell;};
inline constexpr CoastalStrandProp coastalStrand[]={
    {-105,15,3.0f,3},{-109,4,2.3f,2},{-120,11,2.9f,2},{-125,17,3.8f,1},
    {-125,4,2.4f,0},{-126,-5,1.75f,2},{-134,25,3.7f,1},{-134,15,2.8f,2},
    {-140,18,2.1f,3},{-143,31,4.8f,1},{-145,35,3.0f,0},{-148,27,2.6f,0},
    {-116,-7,1.8f,2},{-137,30,1.7f,0},{-138,9,1.6f,2}
};
// Keep the signal glazing in the same mesh as its housing. Channel zero is
// unpowered trim; the other channels are read from the actual campaign state.
inline void arrivalInset(Mesh& mesh,V a,V b,V c,V d,V enamel,float material,float channel){
    const size_t first=mesh.vertices.size();
    mesh.quad(a,b,c,d,enamel,material);
    for(size_t k=first;k<mesh.vertices.size();++k)mesh.vertices[k].u=channel;
}
inline Mesh makeCourseArch(){
    Mesh m;
    using Gate=CourseArch;
    const float y0=Gate::datum(),spring=y0+Gate::spring;
    const V limestone=rgb(210,191,152),chalk=rgb(234,217,178),shade=rgb(118,117,109);
    const V patina=rgb(48,110,111),gold=rgb(210,162,90),joint=rgb(98,96,88);
    const auto pos=[](float depth,float y,float lateral){return V{Gate::x+depth,y,Gate::z+lateral};};
    const auto box=[&](float half,float low,float high,float left,float right,V face,V top){
        const V a=pos(-half,low,left),b=pos(-half,low,right),c=pos(half,low,right),e=pos(half,low,left);
        const V h{0,high-low,0};
        const float material=face.x>.53f?26.f:0.f;
        m.quad(a,b,b+h,a+h,face,material);
        m.quad(c,e,e+h,c+h,face,material);
        m.quad(b,c,c+h,b+h,face*.77f,material);
        m.quad(e,a,a+h,e+h,face*.82f,material);
        m.quad(a+h,b+h,c+h,e+h,top);
        m.quad(a,e,c,b,shade);
    };
    for(float side:{-1.f,1.f}){
        const float t=side*(Gate::inside+Gate::outside)*.5f;
        const auto& bed=shoreSurfaceGrid();
        const float bottom=std::min({bed.height(Gate::x-.56f,Gate::z+t-.51f),bed.height(Gate::x+.56f,Gate::z+t-.51f),
            bed.height(Gate::x-.56f,Gate::z+t+.51f),bed.height(Gate::x+.56f,Gate::z+t+.51f)})-.28f;
        box(.45f,bottom,spring,t-.33f,t+.33f,joint,shade);
        for(int i=0;i<7;++i){
            const float bottomY=mix(bottom,spring,i/7.f);
            const float topY=mix(bottom,spring,(i+1)/7.f);
            const V stone=mix(limestone,chalk,rand01(543u+i*71u)*.65f);
            box(.47f,bottomY+.012f,topY-.012f,t-.35f,t+.35f,stone,chalk);
        }
        box(.56f,bottom,bottom+.48f,t-.46f,t+.46f,shade,limestone);
        box(.52f,bottom+.46f,bottom+.58f,t-.42f,t+.42f,limestone,chalk);
        box(.53f,spring-.28f,spring-.13f,t-.40f,t+.40f,patina,gold);
        box(.56f,spring-.13f,spring,t-.44f,t+.44f,limestone,chalk);
        for(float facing:{-1.f,1.f}){
            const auto stripe=[&](float centre,float half,float depth,V paint){
                const float low=bottom+.58f,high=spring-.28f;
                const float a=centre-facing*half,b=centre+facing*half;
                m.quad(pos(facing*depth,low,a),pos(facing*depth,high,a),
                       pos(facing*depth,high,b),pos(facing*depth,low,b),paint);
            };
            stripe(t,.078f,.477f,patina);
            stripe(t,.012f,.481f,gold);
            // A bronze course gauge sits inside the footprint of each capital.
            // Both approaches see the same three notches under the dial.
            const auto pin=[&](float angle,float radius,float depth){
                return pos(facing*depth,spring-.61f+radius*std::sin(angle),
                           t+facing*radius*std::cos(angle));
            };
            for(int j=0;j<16;++j){
                const float a=j*(PI/8.f),b=(j+1)*(PI/8.f);
                m.quad(pin(a,.208f,.471f),pin(b,.208f,.471f),pin(b,.196f,.519f),pin(a,.196f,.519f),shade,132);
                m.quad(pin(a,.196f,.519f),pin(b,.196f,.519f),pin(b,.145f,.532f),pin(a,.145f,.532f),gold,132);
                m.quad(pin(a,.145f,.532f),pin(b,.145f,.532f),pin(b,.145f,.502f),pin(a,.145f,.502f),joint,132);
                m.tri(pin(a,.145f,.502f),pin(b,.145f,.502f),pin(0,0,.502f),patina,132);
            }
            for(int j=-1;j<=1;++j){
                const float middle=spring-.61f+.061f*j;
                const float radius=j==0?.102f:.067f;
                arrivalInset(m,pos(facing*.506f,middle-.013f,t-radius),pos(facing*.506f,middle+.013f,t-radius),
                    pos(facing*.506f,middle+.013f,t+radius),pos(facing*.506f,middle-.013f,t+radius),chalk,132.f,1.f);
            }
        }
    }
    const auto orbit=[&](float depth,float radius,float angle){
        return pos(depth,spring+radius*std::sin(angle),radius*std::cos(angle));
    };
    const auto band=[&](float a,float b,float inside,float outside,float half,V face,V edge){
        for(float direction:{-1.f,1.f}){
            const float f=direction*half;
            const float start=direction>0?a:b,finish=direction>0?b:a;
            m.quad(orbit(f,inside,start),orbit(f,inside,finish),orbit(f,outside,finish),orbit(f,outside,start),
                   face,face.x>.63f&&face.y>.65f?26.f:0.f);
        }
        m.quad(orbit(-half,inside,a),orbit(-half,inside,b),orbit(half,inside,b),orbit(half,inside,a),edge);
        m.quad(orbit(half,outside,a),orbit(half,outside,b),orbit(-half,outside,b),orbit(-half,outside,a),face);
        for(float end:{a,b})m.quad(orbit(-half,inside,end),orbit(half,inside,end),
                                    orbit(half,outside,end),orbit(-half,outside,end),edge);
    };
    constexpr int stones=21;
    for(int i=0;i<stones;++i){
        const float a=PI*i/stones,b=PI*(i+1)/stones;
        const float rise=i==stones/2?.17f:rand01(4553u+i)*.067f;
        band(a,b,Gate::inside+.012f,Gate::outside-.036f,.419f,joint,joint);
        const V block=mix(limestone,chalk,rand01(541u+i*23u)*.88f);
        band(a+.005f,b-.005f,Gate::inside,Gate::outside+rise,.47f,block,shade);
        band(a+.002f,b-.002f,Gate::inside+.055f,Gate::inside+.25f,.488f,patina,shade);
        band(a+.002f,b-.002f,Gate::inside+.206f,Gate::inside+.23f,.495f,gold,patina);
    }
    // Two trailing salt vines follow the arch shoulders and hang over
    // individual stones, with leaves separated from the masonry in depth.
    for(float facing:{-1.f,1.f})for(int vine=0;vine<3;++vine){
        const float rootAngle=vine==0?.58f:vine==1?2.29f:2.72f;
        const V root=orbit(facing*.53f,Gate::outside+.032f,rootAngle);
        const float drop=vine==1?1.06f:vine==0?.64f:1.34f;
        V previous=root;
        for(int j=1;j<=13;++j){
            const float t=j/13.f;
            const V node=root+V{facing*.044f*t,-drop*t,.086f*std::sin(t*5.7f+vine)};
            const V across{0,0,.013f};
            m.quad(previous-across,previous+across,node+across,node-across,rgb(79,96,54),6.f);
            const float skew=(j%2?1.f:-1.f)*(.102f+.046f*rand01(63u*j+vine));
            const V tip=node+V{facing*.032f,-.089f,skew};
            const V mid=mix(node,tip,.49f)+V{facing*.024f,0,0};
            const V edge{0,.05f,skew*.12f};
            const V leaf=mix(rgb(68,104,65),rgb(141,155,76),rand01(159u*j+vine));
            m.tri(node,mid+edge,tip,leaf,6.f);
            m.tri(node,tip,mid-edge,leaf*.79f,6.f);
            previous=node;
        }
    }
    // A double-sided tide dial crowns the keystone.
    for(float direction:{-1.f,1.f}){
        const auto dial=[&](float radius,float angle,float depth){
            return pos(direction*depth,spring+2.16f+radius*std::sin(angle),direction*radius*std::cos(angle));
        };
        for(int i=0;i<32;++i){
            const float a=2.f*PI*i/32.f,b=2.f*PI*(i+1)/32.f;
            m.quad(dial(.35f,a,.513f),dial(.35f,b,.513f),dial(.35f,b,.456f),dial(.35f,a,.456f),shade,132);
            m.tri(dial(0,0,.535f),dial(.29f,b,.535f),dial(.29f,a,.535f),patina);
            m.quad(dial(.29f,a,.534f),dial(.29f,b,.534f),dial(.35f,b,.513f),dial(.35f,a,.513f),gold);
            m.tri(dial(0,0,.546f),dial(.081f,b,.546f),dial(.081f,a,.546f),chalk,27.f);
            m.quad(dial(.255f,a,.544f),dial(.255f,b,.544f),dial(.282f,b,.544f),dial(.282f,a,.544f),chalk,27.f);
            if(i%4==0)m.tri(dial(.24f,a,.54f),dial(.078f,a+.31f,.54f),dial(.078f,a-.31f,.54f),chalk,27.f);
        }
    }
    return m;
}
// Low, walk-through salt asters and broken shell beds. All roots sample
// the same triangles visible under the player, even on the north-facing bank.
inline void plantLetterVerge(Mesh& field){
    const auto& grid=shoreSurfaceGrid();
    const V dark=rgb(41,87,79),stem=rgb(91,133,73);
    const auto soil=[&](float x,float z){return V{x,grid.height(x,z)-.027f,z};};
    const auto vergeClear=[](float x,float z,float room){
        if(z<26.7f&&x> -27.f-room&&x< -17.f+room&&z>22.4f-room)return false;
        return !LetterWalk::stone(x,z,room)&&!clockPaving(x,z,room)&&!ReplyShelter::paved(x,z,room);
    };
    const auto shoot=[&](V base,unsigned seed,float height,int kind){
        const size_t firstLeaf=field.vertices.size();
        const float a=rand01(seed)*6.283185f;
        const V facing{std::cos(a),0,std::sin(a)},edge{-facing.z,0,facing.x};
        const float bow=kind?.105f:.21f+.22f*rand01(seed+17u);
        const float curl=height*(rand01(seed+22u)-.5f)*.138f;
        const V upper=base+V{0,height,0}+facing*(height*bow)+edge*curl;
        const V tipColor=kind?rgb(142,159,76):mix(rgb(151,182,83),rgb(248,209,93),rand01(seed+41)*.63f);
        const V blade=mix(dark,stem,rand01(seed+23));
        const float width=height*(kind?.029f:.056f+.035f*rand01(seed+8u));
        const V rootA=soil(base.x-edge.x*width,base.z-edge.z*width);
        const V rootB=soil(base.x+edge.x*width,base.z+edge.z*width);
        const V joint=mix(base,upper,.36f)-facing*(height*bow*.29f)+edge*(curl*.72f);
        const V neck=mix(base,upper,.73f)-facing*(height*bow*.32f)+edge*(curl*.39f);
        const V twist=edge*(width*.88f)+facing*(width*.17f);
        const V rim=edge*(width*.51f)+facing*(width*.27f);
        const V left=joint-twist,right=joint+twist,lo=neck-rim,hi=neck+rim;
        field.tri(rootA,rootB,right,blade,60.f);
        field.tri(rootA,right,left,blade*1.04f,60.f);
        field.tri(left,right,hi,blade*1.13f,60.f);
        field.tri(left,hi,lo,mix(blade,tipColor,.32f),60.f);
        field.tri(lo,hi,upper,tipColor,60.f);
        // Wind attaches to actual sections, not altitude on the slope.
        constexpr float weights[]={0,0,.135f,0,.135f,.135f,.135f,.135f,.53f,.135f,.53f,.53f,.53f,.53f,1.f};
        const float phase=base.x*.73f+base.z*.41f;
        for(size_t index=firstLeaf;index<field.vertices.size();++index){
            field.vertices[index].u=weights[index-firstLeaf];
            field.vertices[index].v=phase;
        }
        if(!kind)return;
        const size_t firstBloom=field.vertices.size();
        const V petal=kind==1?rgb(255,185,61):kind==3?rgb(137,195,246):rgb(251,239,210);
        const V heart=kind==3?rgb(244,186,65):rgb(223,119,35);
        const float radius=.081f+.038f*rand01(seed+4);
        const float tilt=.13f+.24f*rand01(seed+12u);
        const auto petalPoint=[&](float theta,float radial,float rise){
            const V arm{std::cos(theta),0,std::sin(theta)};
            return upper+arm*(radial*radius)+V{0,radius*(rise+radial*tilt*dot(arm,facing)),0};
        };
        // Seven overlapping petals. Each has a fold, two shoulders, a round
        // outer edge and its own facet of the ochre pollen centre.
        const float arc=2.f*PI/7.f;
        for(unsigned p=0;p<7u;++p){
            const float theta=a+float(p)*arc;
            const float spread=.88f+.12f*rand01(seed+32u+p);
            const float cup=.24f+.26f*rand01(seed+54u+p);
            const V fold=petalPoint(theta,.51f,.062f);
            const V leftBase=petalPoint(theta-.51f,.49f,.155f);
            const V rightBase=petalPoint(theta+.51f,.49f,.155f);
            const V leftTip=petalPoint(theta-.297f,spread*.88f,cup);
            const V rightTip=petalPoint(theta+.297f,spread*.88f,cup);
            const V tip=petalPoint(theta,spread,cup+.025f);
            const V rimTint=petal*(.97f+.055f*rand01(seed+71u+p));
            const V throat=mix(rimTint,heart,.44f);
            field.tri(upper,leftBase,fold,throat,61.f);
            field.tri(upper,fold,rightBase,throat*.97f,61.f);
            field.tri(fold,leftBase,leftTip,rimTint*.97f,61.f);
            field.tri(fold,leftTip,tip,rimTint,61.f);
            field.tri(fold,tip,rightTip,rimTint*1.04f,61.f);
            field.tri(fold,rightTip,rightBase,rimTint*.92f,61.f);
            field.tri(upper+V{0,radius*.27f,0},petalPoint(theta,.32f,.073f),
                      petalPoint(a+float((p+1u)%7u)*arc,.32f,.073f),heart*(.96f+.15f*rand01(seed+p)),61.f);
        }
        for(size_t index=firstBloom;index<field.vertices.size();++index){
            field.vertices[index].u=1.f;
            field.vertices[index].v=phase;
        }
    };
    const auto shingle=[&](float x,float z,float radius,unsigned seed){
        if(!vergeClear(x,z,radius*1.24f+.035f))return;
        const float spin=rand01(seed)*3.14f;
        const auto point=[&](int i){
            const float angle=spin+(i%7)*(2.f*PI/7.f);
            const float size=radius*(.74f+.44f*rand01(seed+unsigned(i%7)*71u));
            return soil(x+size*std::cos(angle),z+size*.76f*std::sin(angle));
        };
        const V centre=soil(x,z)+V{.02f,radius*.52f+.031f,0};
        const V shade=mix(rgb(83,99,105),rgb(186,167,131),rand01(seed+521));
        V foot[7],rim[7];
        for(int i=0;i<7;++i){
            foot[i]=point(i);
            rim[i]=mix(foot[i],centre,.29f)+V{0,radius*.24f,0};
        }
        for(int i=0;i<7;++i){
            const int j=(i+1)%7;
            field.tri(centre,rim[j],rim[i],shade*(.95f+.17f*rand01(seed+unsigned(i)*3u)),26.f);
            field.quad(foot[i],rim[i],rim[j],foot[j],shade*.78f,26.f);
        }
    };
    // Alternating drifts, with open views at the foot, crest and side entrances.
    struct Bed{float x,z,rx,rz;int clumps,colour;};
    static constexpr Bed beds[]={
        {-26.79f,30.85f,1.47f,.69f,19,1},{-28.50f,30.41f,1.28f,.96f,22,2},
        {-31.47f,30.44f,1.98f,.89f,26,1},{-34.45f,29.27f,1.47f,.69f,18,2},
        {-37.44f,28.95f,2.31f,1.47f,21,1},{-25.60f,35.97f,1.62f,.94f,17,2},
        {-27.84f,35.66f,1.15f,.81f,18,1},{-30.38f,35.91f,2.13f,1.07f,29,2},
        {-32.54f,35.43f,1.02f,.8f,22,1},{-34.52f,36.82f,2.36f,.56f,25,1},
        {-36.98f,37.88f,2.78f,1.59f,27,2},{-40.32f,36.97f,2.05f,2.73f,26,1},
        {-39.76f,31.49f,1.09f,1.6f,15,2},{-30.48f,39.58f,4.14f,1.8f,25,1},
        // Low blue and ivory asters flank the clock plates.
        {-29.14f,22.53f,1.85f,1.26f,24,3},{-27.15f,20.77f,1.42f,.83f,17,2},
        {-25.36f,20.48f,1.24f,.59f,13,3},{-18.68f,20.21f,1.58f,.98f,21,3},
        {-16.72f,22.42f,1.31f,1.09f,18,2},{-15.65f,25.65f,1.88f,.95f,25,3},
        {-14.16f,27.20f,1.66f,1.32f,18,2},{-12.13f,29.49f,2.25f,1.65f,23,3}
    };
    unsigned serial=13581;
    for(const auto& bed:beds){
        for(int i=0;i<bed.clumps;++i){
            serial+=439u;
            const float angle=rand01(serial)*6.283185f;
            const float radial=std::sqrt(rand01(serial+1));
            const float x=bed.x+std::cos(angle)*radial*bed.rx;
            const float z=bed.z+std::sin(angle)*radial*bed.rz;
            if(i%4==0)shingle(x,z,.14f+.31f*rand01(serial+325),serial+18);
            if(!vergeClear(x,z,.25f))continue;
            const float stretch=.28f+.32f*rand01(serial+25);
            for(unsigned k=0;k<9;++k){
                const unsigned seed=serial+k*41u;
                const float px=x+.42f*(rand01(seed+7)-.5f),pz=z+.42f*(rand01(seed+8)-.5f);
                if(!vergeClear(px,pz,.205f))continue;
                const bool flower=k<2&&rand01(seed+31)>.30f;
                shoot(soil(px,pz),seed,stretch*(flower?1.12f:.41f+.52f*rand01(seed+9)),flower?bed.colour:0);
            }
        }
    }
    for(int i=0;i<42;++i){
        const float x=-26.42f-i*.169f;
        for(float side:{-1.f,1.f}){
            serial+=47;
            const float radius=.096f+.14f*rand01(serial+16);
            const float z=33.f+side*(1.69f+radius*1.24f+.18f*rand01(serial+9));
            if(rand01(serial+8)>.24f)shingle(x,z,radius,serial);
        }
    }
}
// Low coastal fans and ledges are part of the letter walk's dressed shore.
// Their bases follow the same triangle mesh as the path, even on side slopes.
inline void plantWindBanks(Mesh& field,std::vector<size_t>* stoneEnds=nullptr){
    const auto& grid=shoreSurfaceGrid();
    const auto soil=[&](float x,float z){return V{x,grid.height(x,z)-.032f,z};};
    const auto clear=[](float x,float z,float span){
        if(clockPaving(x,z,span)||LetterWalk::stone(x,z,span)||ReplyShelter::paved(x,z,span))return false;
        if(x> -27.2f&&x< -18.f&&std::abs(z-33.f-.33f*std::sin((x+26.4f)*.79f))<1.52f+span)return false;
        return true;
    };
    // Exposed slate follows the ridge. Each ledge has a buried perimeter,
    // a darker fractured wall and a thin, sunlit top with an irregular rim.
    struct Ledge{float x,z,rx,rz,rise,turn;};
    static constexpr Ledge ledges[]={
        {-33.6f,39.9f,1.47f,.75f,.67f,-.33f},{-32.4f,39.4f,.94f,.65f,.39f,-.45f},
        {-31.8f,38.68f,.82f,.44f,.24f,.11f},{-35.7f,42.4f,1.52f,.82f,.49f,.28f},
        {-29.9f,41.48f,1.22f,.72f,.48f,-.64f},{-28.85f,40.64f,.71f,.42f,.26f,-.75f},
        {-25.21f,38.39f,1.23f,.75f,.56f,.46f},{-24.06f,38.8f,.82f,.47f,.28f,.37f},
        {-23.47f,39.14f,.49f,.34f,.19f,.25f},{-22.06f,41.5f,1.31f,.74f,.43f,-.5f},
        {-19.7f,37.15f,.92f,.49f,.36f,-.39f},{-19.1f,36.72f,.55f,.33f,.2f,-.48f},
        {-17.14f,38.92f,1.43f,.93f,.57f,.26f},{-16.33f,39.62f,.85f,.54f,.29f,.31f},
        {-32.7f,27.67f,1.19f,.66f,.54f,.18f},{-31.7f,27.91f,.8f,.41f,.32f,.21f},
        {-28.17f,28.37f,.89f,.58f,.39f,-.42f},{-39.43f,28.75f,1.02f,.65f,.31f,.17f},
        // Low outcrops on the turn below the lantern. Leave the walk open.
        {-41.46f,25.64f,.94f,.46f,.29f,.31f},{-40.66f,26.03f,.69f,.38f,.18f,.14f},
        {-45.77f,21.63f,.71f,.43f,.21f,-.32f},{-46.44f,21.72f,.48f,.30f,.14f,-.28f},
        {-49.53f,26.34f,.97f,.54f,.33f,.6f},{-48.84f,26.99f,.62f,.33f,.21f,.69f}
    };
    unsigned serial=71839u;
    for(const auto& ledge:ledges){
        serial+=347u;
        if(!clear(ledge.x,ledge.z,ledge.rx*1.23f))continue;
        const V along{std::cos(ledge.turn),0,std::sin(ledge.turn)},across{-along.z,0,along.x};
        // A common rim keeps all strata welded. Two irregular faults cut the
        // long edges. Height is sampled at the actual buried rim, never on a plane.
        constexpr unsigned count=16u;
        const float skew=rand01(serial+211u)-.5f;
        const float handed=rand01(serial+11u)>.5f?1.f:-1.f;
        const V crest=soil(ledge.x,ledge.z)+V{0,ledge.rise+.045f,0}
            +along*(ledge.rx*skew*.37f)+across*(ledge.rz*.15f*handed);
        V foot[count],baseLip[count],recess[count],rim[count],crown[count];
        const unsigned notch=unsigned(rand01(serial+89u)*15.f);
        for(unsigned k=0;k<count;++k){
            const float theta=(float(k)+rand01(serial+k)*.31f)*2.f*PI/float(count);
            const float u=std::cos(theta),v=std::sin(theta);
            const float cut=(k==notch||k==(notch+7u)%count)?.78f:1.f;
            const float shelf=(.87f+.21f*rand01(serial+12u+k))*cut;
            const V delta=(along*(ledge.rx*(u+.14f*v*handed))+
                across*(ledge.rz*v*(1.f-.26f*u*handed)))*shelf;
            foot[k]=soil(ledge.x+delta.x,ledge.z+delta.z);
            const float tilt=.19f*u*handed+.12f*v+skew*.1f;
            const float height=ledge.rise*(.81f+tilt+.15f*rand01(serial+32u+k));
            const V lift{0,height,0};
            baseLip[k]=mix(foot[k],crest,.086f)+lift*.33f;
            recess[k]=mix(foot[k],crest,.18f)+lift*.34f;
            rim[k]=mix(foot[k],crest,.145f+.04f*rand01(serial+52u+k))+lift*.58f;
            crown[k]=mix(foot[k],crest,.24f+.22f*rand01(serial+66u+k))+lift*.53f;
        }
        const V stone=mix(rgb(95,117,135),rgb(179,161,133),rand01(serial+99u));
        const float variation=rand01(serial+199u);
        // Area-weighted top with shared lighting across the crown seams.
        V faceArea[count]{},sumArea{};
        for(unsigned k=0;k<count;++k){
            faceArea[k]=cross(crown[(k+1u)%count]-crest,crown[k]-crest);
            sumArea=sumArea+faceArea[k];
        }
        const V topNormal=unit(sumArea);
        const V topColor=mix(stone,rgb(180,174,141),.18f);
        const auto topPoint=[&](unsigned idx){
            const V localNormal=unit(faceArea[(idx+count-1u)%count]+faceArea[idx]);
            return Vertex{crown[idx],unit(mix(topNormal,localNormal,.28f)),topColor,62.f,0.f,.93f,variation};
        };
        const auto facet=[&](V p,V q,V s,V tint,float pLayer,float qLayer,float sLayer){
            const V normal=unit(cross(q-p,s-p));
            field.vertices.insert(field.vertices.end(),{
                {p,normal,tint,62.f,0.f,pLayer,variation},
                {q,normal,tint,62.f,0.f,qLayer,variation},
                {s,normal,tint,62.f,0.f,sLayer,variation}});
        };
        for(unsigned k=0;k<count;++k){
            const unsigned j=(k+1u)%count;
            const V tint=stone*(.90f+.21f*rand01(serial+63u+k));
            const auto course=[&](const V* low,const V* high,float bottom,float top,V color){
                facet(low[k],high[k],high[j],color,bottom,top,top);
                facet(low[k],high[j],low[j],color, bottom,top,bottom);
            };
            course(foot,baseLip,0.f,.32f,tint*.83f);
            course(baseLip,recess,.32f,.39f,tint*.66f);
            course(recess,rim,.39f,.75f,tint);
            course(rim,crown,.75f,.93f,mix(tint,rgb(203,184,137),.25f));
            const Vertex topCentre{crest,topNormal,topColor,62.f,0.f,1.f,variation};
            field.vertices.insert(field.vertices.end(),{topCentre,topPoint(j),topPoint(k)});
        }
        if(stoneEnds)stoneEnds->push_back(field.vertices.size());
    }
    if(stoneEnds)return;
    // Sparse gaps between overlapping drifts leave room to read the hill contour.
    struct Drift{float x,z,rx,rz,turn,scale;unsigned fans;};
    // Keep the original field's random sequence independent of the six new ledges.
    serial=71839u+18u*347u; // Authored grass seed, independent of subsequent rock counts.
    static constexpr Drift drifts[]={
        {-38.7f,39.8f,5.3f,2.1f,-.23f,.97f,108u},{-34.32f,38.1f,3.8f,1.56f,-.38f,103u},
        {-33.5f,42.8f,4.8f,2.5f,.31f,.89f,122u},{-30.34f,39.2f,4.2f,2.25f,.24f,142u},
        {-27.82f,36.98f,3.23f,1.4f,-.19f,.92f,105u},{-26.72f,42.23f,4.3f,2.5f,-.59f,.9f,93u},
        {-24.05f,38.65f,3.55f,1.79f,.64f,1.04f,126u},{-22.72f,35.88f,3.46f,1.14f,-.21f,.76f,93u},
        {-19.34f,38.19f,3.74f,2.02f,.52f,.94f,127u},{-17.12f,36.1f,3.41f,1.32f,.15f,.74f,78u},
        {-15.8f,41.31f,4.4f,2.1f,-.35f,.95f,85u},{-30.73f,28.22f,4.9f,1.84f,.22f,.82f,106u},
        {-37.83f,27.54f,4.06f,1.81f,-.24f,.91f,85u},{-25.82f,30.47f,2.4f,.62f,.19f,.65f,42u},
        {-31.08f,23.12f,4.2f,1.77f,-.33f,.93f,97u},{-28.19f,20.35f,3.21f,1.96f,.17f,.90f,95u},
        {-25.07f,18.86f,1.8f,3.61f,-.21f,.79f,88u},{-26.21f,14.3f,3.03f,2.43f,.38f,.92f,93u},
        {-18.94f,18.6f,1.83f,3.51f,.23f,.84f,96u},{-16.99f,22.78f,2.63f,2.96f,.37f,.93f,117u},
        {-15.87f,26.40f,2.21f,3.47f,-.26f,1.05f,105u},{-12.69f,28.75f,3.67f,1.55f,-.32f,.98f,93u},
        {-11.58f,24.23f,3.84f,2.02f,.29f,.87f,84u},{-16.07f,14.1f,4.91f,2.12f,-.54f,.84f,102u},
        // Short, overlapping sweeps following the contour, with a gap to the lantern.
        {-41.32f,25.10f,1.64f,.48f,.38f,.86f,30u},{-40.51f,26.38f,1.72f,.73f,.51f,1.06f,29u},
        {-38.15f,22.58f,1.03f,.47f,.25f,.74f,17u},{-40.98f,21.01f,1.13f,.42f,.18f,.75f,18u},
        {-44.73f,21.87f,1.57f,.55f,-.32f,.94f,31u},{-46.36f,21.11f,1.65f,.68f,-.16f,1.03f,29u},
        {-45.92f,19.63f,1.04f,.54f,-.5f,.75f,16u},{-48.2f,24.65f,1.64f,.58f,.81f,1.07f,26u},
        {-49.08f,25.83f,1.67f,.65f,.54f,.87f,34u},{-47.52f,27.19f,1.62f,.52f,.39f,.91f,21u},
        {-45.29f,26.35f,1.2f,.49f,.05f,.79f,19u},{-42.21f,27.76f,1.38f,.54f,.16f,.85f,26u}
    };
    for(const auto& drift:drifts){
        const float ct=std::cos(drift.turn),st=std::sin(drift.turn);
        for(unsigned fan=0;fan<drift.fans;++fan){
            serial+=923u;
            const float theta=rand01(serial)*2.f*PI;
            const float ring=std::sqrt(rand01(serial+1u));
            const float dx=std::cos(theta)*drift.rx*ring,dz=std::sin(theta)*drift.rz*ring;
            const float x=drift.x+ct*dx-st*dz,z=drift.z+st*dx+ct*dz;
            if(!clear(x,z,.73f)||grid.height(x,z)<WATER+.26f)continue;
            if(z<26.7f&&x> -27.67f&&x< -16.33f&&z>21.74f)continue;
            if(z<23.f&&std::abs(x+22.f)<1.82f)continue;
            bool rock=false;
            for(const auto& ledge:ledges){
                const float u=(x-ledge.x)/ledge.rx,v=(z-ledge.z)/ledge.rz;
                if(u*u+v*v<.67f){rock=true;break;}
            }
            if(rock)continue;
            const float wave=sat(.5f+.31f*std::sin(.86f*x+.42f*z)+.22f*std::cos(z*1.35f-x*.23f));
            const float size=drift.scale*(.31f+.34f*rand01(serial+22u))*(1.f-.29f*ring);
            const V blade=mix(rgb(61,121,94),rgb(170,186,83),sat(.08f+.65f*wave+.31f*rand01(serial+4u)));
            const V gold=mix(blade,rgb(242,216,117),.27f+.44f*wave);
            const float phase=x*.73f+z*.41f;
            for(unsigned k=0;k<7u;++k){
                const unsigned seed=serial+73u*k;
                const float angle=theta+2.39996f*float(k);
                const V outward{std::cos(angle),0,std::sin(angle)},edge{-outward.z,0,outward.x};
                const float offset=size*(.06f+.26f*rand01(seed+9u));
                const V centre=soil(x+outward.x*offset,z+outward.z*offset);
                const float width=size*(.056f+.072f*rand01(seed+12u));
                const V lo=soil(centre.x-edge.x*width,centre.z-edge.z*width);
                const V hi=soil(centre.x+edge.x*width,centre.z+edge.z*width);
                const V reach=(outward*(.24f+.45f*rand01(seed+19u))+V{.16f,0,.08f})*size;
                const float rise=size*(.54f+.53f*rand01(seed+27u));
                V tip=centre+V{0,rise,0}+reach;
                tip.y=std::max(tip.y,grid.height(tip.x,tip.z)+rise*.36f);
                const V bend=mix(centre,tip,.52f)-reach*.26f+V{0,rise*.13f,0};
                const V normal=unit(outward+V{0,1.62f,0});
                const V leaf=blade*(.87f+.22f*rand01(seed+31u));
                const Vertex rootA{lo,normal,leaf*.75f,60.f,0.f,0.f,phase};
                const Vertex rootB{hi,normal,leaf*.75f,60.f,0.f,0.f,phase};
                const Vertex upperA{bend-edge*(width*.68f),normal,leaf,60.f,0.f,.29f,phase};
                const Vertex upperB{bend+edge*(width*.68f),normal,leaf,60.f,0.f,.29f,phase};
                const Vertex point{tip,normal,gold,60.f,0.f,.94f,phase};
                field.vertices.insert(field.vertices.end(),{rootA,rootB,upperB,rootA,upperB,upperA,upperA,upperB,point});
            }
        }
    }
}

// Single immutable contact mesh shared by walking, landing and boot placement.
// Store only the stone faces. Keep the surface grid and foliage out of queries.
struct ShoreRockPatch {
    struct Face {V p,ab,ac;float reciprocal;};
    float x0=1.e6f,x1=-1.e6f,z0=1.e6f,z1=-1.e6f;
    std::vector<Face> triangles;
};
inline const std::vector<ShoreRockPatch>& shoreRockPatches(){
    static const auto patches=[]{
        Mesh tempBank;
        std::vector<size_t> stoneEnds;
        plantWindBanks(tempBank,&stoneEnds);
        std::vector<ShoreRockPatch> result;
        const auto& stream=tempBank.vertices;
        size_t start=0;
        for(const size_t end:stoneEnds){
            ShoreRockPatch rock;
            rock.triangles.reserve((end-start)/3u);
            for(;start+2u<end;start+=3u){
                const V p=stream[start].pos,q=stream[start+1u].pos,s=stream[start+2u].pos;
                const V ab=q-p,ac=s-p;
                const float area=ab.x*ac.z-ab.z*ac.x;
                if(std::abs(area)<.0000001f)continue;
                rock.triangles.push_back({p,ab,ac,1.f/area});
                for(const V point:{p,q,s}){
                    rock.x0=std::min(rock.x0,point.x);rock.x1=std::max(rock.x1,point.x);
                    rock.z0=std::min(rock.z0,point.z);rock.z1=std::max(rock.z1,point.z);
                }
            }
            result.push_back(std::move(rock));
        }
        return result;
    }();
    return patches;
}
inline float shoreOutcropFloor(float x,float z,float soilLevel){
    if(x< -52.f||x> -13.f||z<18.f||z>46.f)return soilLevel;
    float surface=soilLevel;
    for(const auto& rock:shoreRockPatches()){
        if(x<rock.x0||x>rock.x1||z<rock.z0||z>rock.z1)continue;
        for(const auto& face:rock.triangles){
            const float dx=x-face.p.x,dz=z-face.p.z;
            const float u=(dx*face.ac.z-dz*face.ac.x)*face.reciprocal;
            const float v=(face.ab.x*dz-face.ab.z*dx)*face.reciprocal;
            if(u>=-.00002f&&v>=-.00002f&&u+v<=1.00002f)
                surface=std::max(surface,face.p.y+u*face.ab.y+v*face.ac.y);
        }
    }
    return surface;
}
// Salt landing. The visible ground uses the triangulated grid, not the smooth
// simulation surface. All roots and the perimeter of each flat chip follow that grid.
inline void paintLandingVerge(Mesh& svMesh){
    const auto svSoil=[](float svX,float svZ){
        return V{svX,shoreSurfaceGrid().height(svX,svZ),svZ};
    };
    const auto svLeaf=[&](V svBase,V svDir,float svHeight,float svWidth,float svBow,V svLow,V svHigh,float svWave){
        const V svSide{-svDir.z,0.f,svDir.x};
        const V svKnee=svBase+svDir*(svHeight*svBow*.27f)+V{0.f,svHeight*.53f,0.f};
        const V svTip=svBase+svDir*(svHeight*svBow)+V{0.f,svHeight,0.f};
        const V svN=unit(V{svDir.x*.36f,1.f,svDir.z*.36f});
        const V svMid=mix(svLow,svHigh,.64f);
        const Vertex svA{svBase-svSide*svWidth,svN,svLow,88.f,0.f};
        const Vertex svB{svBase+svSide*svWidth,svN,svLow,88.f,0.f};
        const Vertex svC{svKnee+svSide*(svWidth*.77f),svN,svMid,88.f,svWave*.38f};
        const Vertex svD{svKnee-svSide*(svWidth*.77f),svN,svMid,88.f,svWave*.38f};
        const Vertex svE{svTip,svN,svHigh,88.f,svWave};
        svMesh.vertices.insert(svMesh.vertices.end(),{svA,svB,svC,svA,svC,svD,svD,svC,svE});
    };
    const auto svChip=[&](V svBase,float svSize,unsigned svKey){
        const float svTurn=6.2831853f*rand01(svKey);
        const float svFlat=.41f+.37f*rand01(svKey+6u);
        const V svTone=mix(rgb(110,112,121),rgb(215,191,142),rand01(svKey+4u));
        const V svCap=svBase+V{-.09f*svSize,.25f*svSize+.013f,.07f*svSize};
        V svRim[6],svFoot[6];
        for(int svI=0;svI<6;++svI){
            const float svTheta=svTurn+float(svI)*1.04719755f;
            const float svLength=svSize*(.64f+.4f*rand01(svKey+20u+unsigned(svI)));
            const V svPt=svSoil(svBase.x+std::cos(svTheta)*svLength,svBase.z+std::sin(svTheta)*svLength*svFlat);
            svRim[svI]=mix(svPt,svCap,.19f)+V{0.f,.011f,0.f};
            svFoot[svI]=svPt-V{0.f,.032f,0.f};
        }
        for(int svI=0;svI<6;++svI){
            const int svJ=(svI+1)%6;
            svMesh.tri(svCap,svRim[svJ],svRim[svI],svTone*(svI<3?.97f:1.07f),26.f);
            svMesh.quad(svRim[svI],svRim[svJ],svFoot[svJ],svFoot[svI],svTone*.69f,26.f);
        }
    };
    // Alternating islands frame the lamps without narrowing the walk or the view.
    struct SaltBed{float z,offset,span,depth,reach;int blooms;};
    constexpr SaltBed svBeds[]={
        {-48.35f,-2.17f,1.82f,.94f,.36f,1},{-47.6f,2.37f,1.62f,1.03f,.40f,2},
        {-45.8f,-2.63f,1.39f,1.39f,.52f,2},{-44.73f,2.65f,1.71f,1.40f,.37f,1},
        {-43.14f,-3.65f,2.32f,1.45f,.54f,1},{-42.29f,2.17f,1.53f,.97f,.38f,2},
        {-40.51f,-2.1f,1.61f,1.12f,.33f,2},{-39.5f,3.15f,2.05f,1.65f,.51f,1},
        {-37.81f,-2.88f,1.80f,1.28f,.43f,1},{-36.3f,2.45f,1.72f,.95f,.34f,2}
    };
    unsigned svSeed=824513u;
    for(const auto& svBed:svBeds){
        for(int svB=0;svB<66;++svB){
            svSeed+=79u;
            const float svPhase=rand01(svSeed)*6.2831853f,svRadius=std::sqrt(rand01(svSeed+1u));
            const float svZ=svBed.z+svRadius*svBed.span*std::sin(svPhase);
            const float svX=shoreLandingTrailCenter(svZ)+svBed.offset+svRadius*svBed.depth*std::cos(svPhase);
            if(shoreTrail(svX,svZ)>.62f||shoreLandingBluffAt(svX,svZ,-.12f))continue;
            const V svGround=svSoil(svX,svZ);
            if(svGround.y<WATER+.12f)continue;
            const V svRoot=svGround-V{0.f,.031f,0.f};
            const float svShade=rand01(svSeed+12u);
            const V svLow=mix(rgb(29,72,72),rgb(71,99,44),svShade);
            const V svHigh=mix(rgb(122,186,133),rgb(223,218,103),.21f+.64f*svShade);
            const float svTall=svBed.reach*(1.14f-.52f*svRadius)*(.55f+.67f*rand01(svSeed+9u));
            for(unsigned svK=0;svK<5u;++svK){
                const float svA=svPhase+float(svK)*2.39996f;
                const V svDir{std::cos(svA),0.f,std::sin(svA)};
                svLeaf(svRoot+svDir*.034f,svDir,svTall*(.55f+.59f*rand01(svSeed+svK+16u)),.018f+.026f*svShade,
                       .32f+.81f*rand01(svSeed+svK+22u),svLow,svHigh,.053f);
            }
            if(svB%5==1&&svRadius<.86f){
                const V svStem{std::cos(svPhase),0.f,std::sin(svPhase)};
                const float svRise=svTall*1.14f;
                const V svBud=svRoot+svStem*(svRise*.22f)+V{0.f,svRise,0.f};
                svLeaf(svRoot,svStem,svRise,.012f,.22f,svLow,svHigh,0.f);
                const V svPetal=svBed.blooms==1?rgb(255,218,117):rgb(218,239,250);
                for(int svP=0;svP<5;++svP){
                    const float svTheta=svPhase+float(svP)*1.256637f;
                    const V svAx{std::cos(svTheta),0.f,std::sin(svTheta)},svAcross{-svAx.z,0.f,svAx.x};
                    const V svCorner=svBud+svAx*.047f+V{0.f,.019f,0.f};
                    svMesh.quad(svBud,svCorner+svAcross*.027f,svBud+svAx*.077f+V{0.f,.043f,0.f},svCorner-svAcross*.027f,svPetal,88.f);
                }
                svMesh.tri(svBud+V{-.023f,.022f,-.02f},svBud+V{0.f,.023f,.031f},svBud+V{.026f,.026f,-.01f},rgb(255,165,51),88.f);
            }
        }
    }
    for(unsigned svI=0;svI<234u;++svI){
        const unsigned svKey=78109u+svI*67u;
        const float svZ=-49.7f+14.f*rand01(svKey);
        const float svBank=(svI&1u)?1.f:-1.f;
        const float svOff=.59f+1.62f*rand01(svKey+1u);
        const float svX=shoreLandingTrailCenter(svZ)+svOff*svBank;
        if(shoreLandingBluffAt(svX,svZ,0.f))continue;
        const float svSize=(.036f+.125f*rand01(svKey+2u))*(svOff<1.12f?.58f:1.f);
        svChip(svSoil(svX,svZ),svSize,svKey+7u);
    }
}
inline void layRadioPaths(Mesh& bank);
inline Mesh makeShore(){Mesh m;land(m);groundShoreTrees(m);shoreLandingArt(m);paintLandingVerge(m);plantLetterVerge(m);plantWindBanks(m);layRadioPaths(m);return m;}
inline Mesh makePlants(){
    Mesh m;flora(m);
    size_t kept=0;
    for(size_t i=0;i+2<m.vertices.size();i+=3){
        bool overStone=false;
        for(size_t j=0;j<3;++j){
            const V location=m.vertices[i+j].pos;
            if(clockPaving(location.x,location.z,.24f)||LetterWalk::stone(location.x,location.z,.25f)||
                ReplyShelter::paved(location.x,location.z,.28f)){overStone=true;break;}
        }
        if(overStone)continue;
        for(size_t j=0;j<3;++j)m.vertices[kept++]=m.vertices[i+j];
    }
    m.vertices.resize(kept);
    return m;
}
inline void appendArchiveMasts(Mesh& m,float left,float front,float pitch);
namespace ArchiveGallery121{
struct Masonry{
    Mesh& m;
    void box(float x0,float x1,float y0,float y1,float z0,float z1,V c,float mat=0.f)const{
        if(x1<x0)std::swap(x0,x1);
        if(z1<z0)std::swap(z0,z1);
        const V a{x0,y0,z0},b{x1,y0,z0},d{x0,y0,z1},e{x1,y0,z1},rise{0,y1-y0,0};
        m.quad(a,a+rise,b+rise,b,c,mat);
        m.quad(d,e,e+rise,d+rise,c*.83f,mat);
        m.quad(a,d,d+rise,a+rise,c*.94f,mat);
        m.quad(b,b+rise,e+rise,e,c*.87f,mat);
        m.quad(a+rise,d+rise,e+rise,b+rise,c*1.13f,mat);
        m.quad(a,b,e,d,c*.66f,mat);
    }
    void front(float x0,float x1,float y0,float y1,float z,V c,float mat=0.f)const{
        if(x1<x0)std::swap(x0,x1);
        m.quad({x0,y0,z},{x0,y1,z},{x1,y1,z},{x1,y0,z},c,mat);
    }
};
}
inline void appendStacks118(Mesh& m){
    // Keep the existing stepped silhouette; replace the billboard faces
    // with bonded piers, recessed reading bays and divided sea glass.
    const ArchiveGallery121::Masonry stone{m};
    const V basalt=rgb(53,61,80),dusk=rgb(82,91,115),deep=rgb(51,62,82),
            slate=rgb(106,114,136),plaster=rgb(135,142,153),
            pewter=rgb(132,145,149),bronze=rgb(128,104,87),
            wax=rgb(204,155,104),vellum=rgb(160,161,143),rift=rgb(96,104,130);
    struct Bay{float a,b,top;};
    constexpr Bay bays[]={{73.6f,77.3f,21.1f},{77.6f,81.3f,22.2f},{81.6f,85.3f,23.4f},
        {85.6f,89.4f,22.4f},{92.7f,95.f,21.8f},{95.3f,98.f,21.f}};
    for(float side:{-1.f,1.f})for(int bay=0;bay<6;++bay){
        const auto spec=bays[bay];
        const float bound=std::max(archiveWidth(spec.a),archiveWidth(spec.b));
        const float x=side*(bound+2.76f),z0=spec.a,z1=spec.b,top=spec.top;
        const auto block=[&](float inner121,float outer121,float a,float b,float lo,float hi,V c,float mat=0.f){
            stone.box(x+side*inner121,x+side*outer121,lo,hi,a,b,c,mat);
        };
        const auto face=[&](float d,float a,float b,float lo,float hi,V c,float mat=0.f){
            const float plane=x+side*d;
            const V p{plane,lo,a},q{plane,lo,b},r{plane,hi,b},s{plane,hi,a};
            if(side>0)m.quad(p,q,r,s,c,mat);else m.quad(q,p,s,r,c,mat);
        };
        const float lo=z0+.39f,hi=z1-.39f,mid=(lo+hi)*.5f;
        const float spring=17.10f+.31f*(top-21.0f);
        const float rise=.74f+.14f*(top-21.0f);
        const auto crown=[&](float z){
            const float u=(z-mid)/((hi-lo)*.5f);
            return spring+rise*std::sqrt(std::max(0.f,1.f-u*u));
        };
        // Sea masonry extends below the original water. Deep reveals and a
        // lead drip run are part of the wall, not unconnected floating stripes.
        block(-.35f,.88f,z0-.144f,z1+.144f,WATER-.44f,10.32f,basalt,18.f);
        block(-.47f,.91f,z0-.11f,z1+.11f,9.82f,10.05f,slate);
        block(-.38f,.83f,z0-.06f,z1+.06f,10.24f,10.46f,pewter);
        block(.55f,1.03f,z0,z1,10.32f,top-.20f,deep,18.f);
        for(float z:{z0,z1-.37f}){
            const float topPier=top-.15f;
            block(-.23f,.59f,z,z+.37f,10.32f,topPier,dusk);
            for(float y:{10.46f,12.13f,13.97f,15.76f,17.59f})
                block(-.285f,.62f,z-.032f,z+.40f,y,y+.104f,slate);
            block(-.32f,.22f,z+.093f,z+.29f,10.68f,15.69f,plaster);
            block(-.35f,.64f,z-.086f,z+.454f,15.72f,15.96f,bronze);
            block(-.30f,.12f,z+.125f,z+.26f,16.14f,top-.45f,pewter);
        }
        for(int level=0;level<3;++level){
            const float y=10.50f+1.44f*float(level),cell=(hi-lo)/7.f;
            block(-.11f,.53f,lo,hi,y-.092f,y+.037f,slate);
            face(-.125f,lo+.014f,hi-.014f,y-.064f,y-.037f,bronze,6.f);
            for(int k=0;k<7;++k){
                const int code=(k*11+level*7+bay*13+(side<0?2:0))%9;
                if(code==4||code==8)continue;
                const float start=lo+cell*float(k)+.027f,end=start+cell-.054f;
                const float h=y+.74f+.039f*float(code);
                block(.078f,.52f,start,end,y+.040f,h,code<3?rift:code>5?dusk:rgb(93,80,84));
                face(.073f,start+.051f,end-.047f,h-.189f,h-.111f,code%2?vellum:bronze,6.f);
            }
        }
        block(-.30f,.57f,z0-.02f,z1+.02f,14.82f,15.08f,slate);
        block(-.35f,.64f,z0-.025f,z1+.025f,15.07f,15.16f,bronze);
        // Four narrow individual panes under a restrained porcelain arch.
        block(.25f,.53f,lo,hi,15.13f,spring,rift);
        for(int n=0;n<4;++n){
            const float a=mix(lo,hi,n*.25f)+.037f,b=mix(lo,hi,(n+1)*.25f)-.037f;
            face(.221f,a,b,15.18f,16.31f,n%2?rgb(112,137,150):rgb(95,119,140),6.f);
            face(.220f,a,b,16.35f,spring,n%2?rgb(132,151,157):rgb(119,138,152),6.f);
            const V p{x+side*.22f,spring-.005f,a},q{x+side*.22f,spring-.005f,b};
            const V r{x+side*.22f,crown(b),b},s{x+side*.22f,crown(a),a};
            if(side>0)m.quad(p,q,r,s,rgb(147,161,170),6.f);
            else m.quad(q,p,s,r,rgb(147,161,170),6.f);
            face(.207f,a+.031f,a+.071f,16.40f,std::max(16.45f,crown(a)-.145f),rgb(169,175,171),6.f);
        }
        for(int n=0;n<=4;++n){
            const float z=mix(lo,hi,n*.25f);
            block(.122f,.38f,z-.036f,z+.036f,15.14f,crown(z)+.023f,pewter);
        }
        block(.116f,.33f,lo,hi,16.27f,16.351f,bronze);
        for(int n=0;n<12;++n){
            const float a=mix(lo,hi,float(n)/12.f),b=mix(lo,hi,float(n+1)/12.f);
            const V a0{x+side*.106f,crown(a),a},b0{x+side*.106f,crown(b),b};
            const V a1=a0+V{0,.17f,0},b1=b0+V{0,.17f,0},inner121{side*.14f,0,0};
            if(side>0){
                m.quad(a0,b0,b1,a1,plaster);m.quad(a0+inner121,b0+inner121,b0,a0,bronze);
            }else{
                m.quad(b0,a0,a1,b1,plaster);m.quad(b0+inner121,a0+inner121,a0,b0,bronze);
            }
        }
        // Divided masonry above the arch and the small sill shadow below it.
        for(int n=0;n<12;++n){
            const float a=mix(lo,hi,float(n)/12.f),b=mix(lo,hi,float(n+1)/12.f);
            const V p{x+side*.18f,crown(a)+.163f,a},q{x+side*.18f,crown(b)+.163f,b};
            const V r{x+side*.18f,top-.34f,b},s{x+side*.18f,top-.34f,a};
            if(side>0)m.quad(p,q,r,s,n<6?dusk:dusk*.96f);
            else m.quad(q,p,s,r,n<6?dusk:dusk*.96f);
        }
        block(-.24f,.82f,z0-.065f,z1+.065f,top-.41f,top-.29f,bronze);
        block(-.31f,.87f,z0-.098f,z1+.098f,top-.29f,top-.11f,pewter);
        if((bay+(side<0.f?1:0))%2==0){
            const float at=z0+.20f;
            block(-.46f,-.19f,at-.14f,at+.14f,14.99f,15.51f,bronze);
            block(-.54f,-.26f,at-.191f,at+.191f,15.51f,15.60f,pewter);
            face(-.467f,at-.085f,at+.085f,15.085f,15.416f,wax,2.f);
            face(-.479f,at-.105f,at+.105f,15.16f,15.200f,bronze,6.f);
        }
    }
}

inline void appendSeaGallery118(Mesh& m){
    // Secondary architecture sits beyond the walk limit at z=94. Neither
    // the sea opening nor the two foreground interaction stands is filled.
    const ArchiveGallery121::Masonry stone{m};
    const V heel=rgb(48,59,80),ash=rgb(77,86,108),cap=rgb(145,153,156),
            ink=rgb(52,68,84),brass=rgb(149,121,94),verdigris=rgb(102,123,121),
            lamp=rgb(215,164,103),sea=rgb(89,108,133),broken=rgb(105,121,143);
    // The north reach meets both side channels without a wedge of empty sky.
    m.quad({-81.f,WATER,118.f},{-81.f,WATER,720.f},{81.f,WATER,720.f},
           {81.f,WATER,118.f},rgb(72,110,131),134.f);
    for(size_t north130=m.vertices.size()-6;north130<m.vertices.size();++north130)
        m.vertices[north130].u=2.8f;
    const auto front=[&](float side,float a,float b,float lo,float hi,float z,V c,float mat=0.f){
        stone.front(side*a,side*b,lo,hi,z,c,mat);
    };
    for(float s:{-1.f,1.f}){
        for(int depth=0;depth<3;++depth){
            const float z=95.15f+4.67f*float(depth),clearWidth121=4.30f+.53f*float(depth);
            const float top=19.32f+.44f*float(depth),end=14.13f;
            const auto join=[&](float a,float b,float lo,float hi,float u,float v,V c,float mat=0.f){
                stone.box(s*a,s*b,lo,hi,z+u,z+v,c,mat);
            };
            const float zUnder=depth==2?.82f:4.67f;
            join(clearWidth121,end,11.44f,11.68f,-.18f,zUnder,heel);
            join(clearWidth121,end,top-.11f,top+.66f,-.10f,zUnder,ash);
            join(clearWidth121-.15f,end+.14f,top-.23f,top-.102f,-.19f,.70f,cap);
            join(clearWidth121-.105f,end+.09f,top+.62f,top+.78f,-.164f,.52f,verdigris);
            for(int n=0;n<3;++n){
                const float x=clearWidth121+3.12f*float(n),reach=depth==0?.57f:.43f;
                join(x-.12f,x+reach+.12f,WATER-.60f,11.56f,-.212f,1.21f,heel,18.f);
                join(x,x+reach,11.43f,top+.12f,-.08f,.72f,ash);
                join(x-.09f,x+reach+.09f,11.45f,11.81f,-.172f,.85f,cap);
                join(x-.035f,x+reach+.04f,12.06f,12.15f,-.146f,.745f,verdigris);
                join(x-.061f,x+reach+.06f,top-.52f,top-.36f,-.154f,.74f,cap);
                front(s,x+.065f,x+.17f,12.35f,top-.56f,z-.088f,cap);
                if(depth==0&&n<2){
                    const float a=x+reach+.04f,b=x+3.12f-.044f;
                    // Real-depth sill, the shutters stop at mid-height. Each
                    // bay is framed separately and none crosses the opening.
                    if(n==1)join(a,b,11.6f,14.16f,.24f,.94f,ink);
                    else{
                        join(a,b,12.16f,12.32f,.28f,.86f,verdigris);
                        join(a,b,13.05f,13.173f,.28f,.86f,cap);
                        for(int l=0;l<5;++l){
                            const float k=mix(a,b,.085f+.189f*float(l));
                            join(k-.023f,k+.023f,12.31f,13.08f,.36f,.46f,brass);
                        }
                    }
                    join(a,b,14.13f,14.29f,.35f,1.03f,cap);
                    for(int pane=0;pane<3;++pane){
                        const float l=mix(a,b,float(pane)/3.f)+.019f;
                        const float r=mix(a,b,float(pane+1)/3.f)-.019f;
                        // A narrow open clerestory above the three glazed lights.
                        if(n==0&&pane==1){
                            // One open light on each side; the real sea and farther posts
                            // show through. A lock and a weathered sill stay attached.
                            join(l,r,14.294f,14.43f,.28f,.92f,verdigris);
                            join(l+.045f,r-.045f,16.96f,17.16f,.52f,.76f,cap);
                            join(l+.03f,l+.11f,14.43f,14.56f,.36f,.54f,brass);
                        }else{
                            front(s,l,r,14.29f,17.25f,z+.47f,pane==1?broken:sea,6.f);
                            front(s,l+.083f,l+.141f,14.42f,16.71f,z+.466f,broken,6.f);
                        }
                        join(l-.019f,l+.037f,14.222f,17.92f,.306f,.59f,verdigris);
                    }
                    join(b-.055f,b+.016f,14.222f,17.92f,.306f,.62f,verdigris);
                    join(a,b,17.19f,17.31f,.29f,.80f,brass);
                    join(a,b,17.82f,18.005f,.28f,.91f,cap);
                }
                if((depth==0&&n!=1)||(depth==1&&n==1)){
                    const float k=x+reach*.49f,y=15.28f;
                    join(k-.13f,k+.13f,y-.28f,y+.24f,-.236f,.023f,ink);
                    join(k-.21f,k+.21f,y+.238f,y+.349f,-.323f,.02f,verdigris);
                    join(k-.16f,k+.16f,y-.285f,y-.212f,-.287f,.016f,brass);
                    front(s,k-.085f,k+.085f,y-.197f,y+.204f,z-.244f,lamp,2.f);
                    front(s,k-.117f,k+.117f,y-.048f,y-.017f,z-.25f,brass,6.f);
                }
            }
        }
        // The two low quay silhouettes recede toward the vanishing point,
        // but end below the principal actor composition.
        for(int n=0;n<2;++n){
            const float x=s*(10.8f+6.9f*float(n)),z=148.f+26.f*float(n)+s*7.f;
            const float h=9.18f+float(n)*2.31f;
            stone.box(x-2.2f,x+2.2f,WATER-.33f,4.71f,z,z+7.3f,heel);
            stone.box(x-.48f,x+.48f,4.7f,h,z+1.6f,z+2.34f,ash);
            stone.box(x-1.18f,x+1.18f,h-.04f,h+.40f,z+1.33f,z+2.71f,verdigris);
            stone.front(x-.116f,x+.116f,h+.08f,h+.236f,z+1.32f,lamp*.72f,6.f);
        }
    }
    // A straight old stone coping supports a light two-rail iron balustrade.
    // Its footing meets the terrace and its entire front stays beyond z=94.
    const float edge=archiveTerrain(0.f,94.5f)-.22f;
    stone.box(-11.53f,11.53f,WATER-.31f,edge-.055f,94.54f,95.20f,heel,18.f);
    stone.box(-11.55f,11.55f,edge-.071f,edge+.069f,94.43f,95.21f,cap);
    stone.box(-11.45f,11.45f,edge+.07f,edge+.117f,94.50f,94.63f,verdigris);
    for(int n=-10;n<=10;++n){
        const float x=float(n)*1.13f;
        const bool spine=n%3==0;
        const float w=spine?.053f:.023f;
        stone.box(x-w,x+w,edge+.081f,edge+.84f,94.51f,94.62f,spine?brass:ink);
        if(spine)stone.box(x-.077f,x+.077f,edge+.064f,edge+.21f,94.475f,94.665f,verdigris);
    }
    stone.box(-11.5f,11.5f,edge+.28f,edge+.323f,94.526f,94.62f,ink);
    stone.box(-11.56f,11.56f,edge+.82f,edge+.885f,94.478f,94.667f,brass);
    stone.box(-11.53f,11.53f,edge+.885f,edge+.911f,94.498f,94.65f,cap);
}
inline void appendArchiveAisles122(Mesh& m,float left,float front,float pitch){
    // Ordinary play: each witness gets a distinct inhabited edge; material and
    // light narrow the view toward the old arch without putting scenery in it.
    // This whole pass ends before the control ring's north side and sea gallery.
    const ArchiveGallery121::Masonry stone{m};
    const V heel=rgb(48,59,79),umber=rgb(99,83,82),ash=rgb(78,92,111),
        vellum122=rgb(176,165,141),arch=rgb(158,159,157),nacre=rgb(178,175,160),ink=rgb(46,66,82),
        bronze=rgb(140,111,84),oxide=rgb(99,127,128),wax=rgb(220,171,112);
    const auto witness=[&](const Stop& stop,bool west){
        const float side=west?-1.f:1.f,z=stop.z;
        const float y=floorAt(4,stop.x,z),half=west?3.49f:3.02f;
        const float a=z-half,b=z+half;
        const float x=std::max(archiveWidth(a),std::max(archiveWidth(z),archiveWidth(b)))+.94f;
        const V roof=west?rgb(71,105,121):rgb(116,91,88);
        const auto box=[&](float u,float v,float lo,float hi,float start,float end,V c,float mat=0.f){
            stone.box(side*(x+u),side*(x+v),y+lo,y+hi,start,end,c,mat);
        };
        const auto at=[&](float d,float h,float t){return V{side*(x+d),y+h,t};};
        const auto face=[&](float d,float lo,float hi,float start,float end,V c,float mat=0.f){
            const V p=at(d,lo,start),q=at(d,lo,end),r=at(d,hi,end),s=at(d,hi,start);
            if(side>0.f)m.quad(p,q,r,s,c,mat);else m.quad(q,p,s,r,c,mat);
        };
        const float top=west?3.87f:3.17f;
        // Continuous quay, with alternating solid and open furniture-width bays.
        // The quay footing and gutter are outside the existing navigable rim.
        box(-.13f,3.35f,WATER-y-.58f,.24f,a-.26f,b+.26f,heel,18.f);
        box(-.24f,3.47f,.14f,.28f,a-.31f,b+.31f,arch);
        box(.13f,3.15f,.27f,.43f,a,b,oxide);
        const int bays=3;
        for(int n=0;n<=bays;++n){
            const float t=mix(a,b,float(n)/float(bays));
            box(-.04f,.47f,.26f,top-.015f,t-.123f,t+.123f,arch);
            box(-.09f,.53f,.39f,.51f,t-.172f,t+.172f,oxide);
            box(-.08f,.54f,top-.37f,top-.25f,t-.17f,t+.17f,bronze);
            box(2.87f,3.23f,.26f,top-.48f,t-.123f,t+.123f,ash);
            if((west&&n==1)||(!west&&n==2)){
                box(-.33f,.044f,2.09f,2.55f,t-.135f,t+.135f,bronze);
                box(-.369f,.023f,2.54f,2.65f,t-.194f,t+.194f,roof);
                face(-.336f,2.17f,2.47f,t-.084f,t+.084f,wax,2.f);
            }
        }
        box(2.96f,3.25f,.27f,top-.46f,a,b,west?ash:umber);
        box(-.21f,.44f,top-.24f,top+.05f,a-.08f,b+.08f,roof);
        box(2.85f,3.25f,top-.64f,top-.34f,a-.08f,b+.08f,roof);
        // A windward lap of roof overhangs attached columns, with a folded
        // return to the rear collar. The silhouette is not another flat wall.
        const auto roofPoint=[&](float t,float u,float seam){
            return at(mix(-.36f,3.48f,t),top+.29f-.74f*t+seam,u);
        };
        for(int k=0;k<9;++k){
            const float p=mix(a-.26f,b+.26f,float(k)/9.f);
            const float q=mix(a-.26f,b+.26f,float(k+1)/9.f);
            const V shade=k%3?roof:roof*1.14f;
            if(side>0.f)m.quad(roofPoint(0.f,p,0),roofPoint(0.f,q,0),
                roofPoint(1.f,q,0),roofPoint(1.f,p,0),shade);
            else m.quad(roofPoint(0.f,q,0),roofPoint(0.f,p,0),
                roofPoint(1.f,p,0),roofPoint(1.f,q,0),shade);
            box(-.405f,-.35f,top+.128f,top+.294f,p,q,shade);
        }
        box(-.413f,-.354f,top+.133f,top+.185f,a-.27f,b+.27f,bronze);
        for(float end:{a-.261f,b+.261f}){
            m.tri(at(-.36f,top+.29f,end),at(3.48f,top-.45f,end),
                  at(-.36f,top-.45f,end),roof*.79f);
            box(-.398f,-.336f,top-.16f,top+.14f,end-.036f,end+.036f,oxide);
        }
        for(int n=0;n<bays;++n){
            const float lo=mix(a,b,float(n)/3.f)+.145f,hi=mix(a,b,float(n+1)/3.f)-.145f;
            box(.19f,2.94f,.54f,.77f,lo,hi,ink);
            box(.071f,1.07f,.75f,.837f,lo,hi,arch);
            if(west){
                // Weather desk: cold light in the narrow cast window and
                // open background above the hand-height sill. Copper vanes
                // lean toward the west inlet and drain to the same foundation.
                box(1.74f,2.34f,.69f,.804f,lo+.04f,hi-.04f,oxide);
                for(int i=0;i<3;++i){
                    const float c=mix(lo,hi,.166f+.333f*float(i));
                    face(2.38f,1.26f,2.32f,c-.171f,c+.171f,rgb(103,147,167),6.f);
                    box(2.29f,2.56f,1.28f,2.47f,c-.207f,c-.172f,bronze);
                    box(2.29f,2.56f,1.28f,2.47f,c+.171f,c+.207f,bronze);
                    face(2.274f,1.60f,1.66f,c-.179f,c+.179f,nacre,6.f);
                    const V l=at(.23f,2.53f,c-.177f),r=at(.23f,2.53f,c+.177f);
                    const V r2=at(.87f,2.89f,c+.177f),l2=at(.87f,2.89f,c-.177f);
                    if(side>0)m.quad(l,r,r2,l2,oxide);else m.quad(r,l,l2,r2,oxide);
                    box(.855f,1.67f,2.84f,2.91f,c-.064f,c+.064f,bronze);
                }
            }else if(n<2){
                // Stopped mail: a bronze slot set in scrubbable pale tile,
                // with folded envelopes recessed inside the dead-letter pigeonholes.
                box(.69f,1.16f,.86f,1.95f,lo,hi,umber);
                box(.55f,.73f,1.31f,1.43f,lo+.28f,hi-.24f,arch);
                face(.543f,1.339f,1.408f,lo+.37f,hi-.34f,ink,6.f);
                for(int i=0;i<5;++i){
                    const float p=mix(lo,hi,float(i)/5.f)+.03f,q=mix(lo,hi,float(i+1)/5.f)-.03f;
                    box(.575f,1.09f,.89f,1.13f,p,q,ink);
                    if(i!=2)face(.564f,.934f,1.063f,p+.037f,q-.047f,
                        i%2?vellum122:oxide,6.f);
                }
                box(.64f,1.13f,1.96f,2.035f,lo,hi,bronze);
            }else{
                for(int i=0;i<5;++i){
                    const float h=.88f+.212f*float(i);
                    box(.73f,1.24f,h,h+.145f,lo,hi,i%2?ash:umber);
                }
                box(.632f,.74f,.87f,1.99f,lo+.086f,lo+.154f,bronze);
                box(.632f,.74f,.87f,1.99f,hi-.154f,hi-.086f,bronze);
            }
        }
        if(west){
            // Closed downspout returns to the quay; no wire across the route.
            const float t=b+.18f;
            box(-.29f,-.198f,.261f,top+.15f,t-.064f,t+.064f,oxide);
            for(float h:{.45f,1.54f,2.59f}){
                box(-.314f,.031f,h,h+.081f,t-.09f,t+.09f,bronze);
            }
        }
    };
    const auto& stops=archiveStops();
    witness(stops[5],true);
    witness(stops[6],false);

    // A small sequence of piers and attached lamps compresses the empty
    // mid-ground as the two wings meet. Each footing is outside the rim.
    // The compass-actuated tracks, deck and the existing arches remain intact.
    constexpr float stations[]={41.7f,46.2f,51.0f,57.15f,60.85f};
    for(float side:{-1.f,1.f})for(int rank=0;rank<5;++rank){
        const float z=stations[rank];
        const float bound=std::max(archiveWidth(z-.32f),std::max(archiveWidth(z),archiveWidth(z+.32f)));
        const float x=bound+.84f;
        const float deck=archiveTerrain(side*(archiveWidth(z)-.72f),z);
        const float h=deck+2.32f+.17f*(rank%3);
        const auto slab=[&](float a,float b,float lo,float hi,float u,float v,V c,float mat=0.f){
            stone.box(side*(x+a),side*(x+b),lo,hi,z+u,z+v,c,mat);
        };
        slab(-.27f,.84f,WATER-.45f,deck+.364f,-.309f,.309f,heel,18.f);
        slab(-.35f,.92f,deck+.283f,deck+.473f,-.32f,.33f,arch);
        slab(-.093f,.48f,deck+.36f,h+.083f,-.183f,.183f,ash);
        slab(-.151f,.55f,deck+.62f,deck+.706f,-.215f,.215f,oxide);
        slab(-.167f,.531f,h-.613f,h-.532f,-.218f,.218f,bronze);
        slab(-.22f,.569f,h-.16f,h+.017f,-.263f,.263f,arch);
        slab(-.35f,-.03f,h-.465f,h-.10f,-.136f,.136f,ink);
        slab(-.381f,-.071f,h-.224f,h-.097f,-.073f,.073f,wax,2.f);
        slab(-.406f,.035f,h-.084f,h-.015f,-.174f,.174f,oxide);
        if(rank==0||rank==3){
            slab(.45f,1.31f,deck+.36f,h-1.16f,-.187f,.187f,ink);
            slab(.39f,1.36f,h-1.17f,h-1.072f,-.201f,.201f,oxide);
        }
    }
    // Small twin enamel inlays on the existing triangles; they are not flags
    // for interactions, and stop before the active control ring floor.
    const auto porcelain=[&](float x,float z,bool east){
        const float l=left+pitch*std::floor((x-left)/pitch);
        const float f=front+pitch*std::floor((z-front)/pitch);
        const float a=archiveTerrain(l,f),b=archiveTerrain(l+pitch,f);
        const float c=archiveTerrain(l,f+pitch),d=archiveTerrain(l+pitch,f+pitch);
        const auto p=[&](float u,float v,float lift){
            return V{l+u*pitch,a*(1.f-std::max(u,v))+d*std::min(u,v)+
              (u>v?b*(u-v):c*(v-u))+lift,f+v*pitch};
        };
        const V c0=east?rgb(105,128,133):rgb(121,138,152),c1=rgb(157,147,123);
        // Stay on the same triangle instead of spanning the terrain diagonal.
        m.quad(p(.15f,.37f,.013f),p(.15f,.85f,.013f),p(.55f,.85f,.013f),p(.55f,.57f,.013f),c0,6.f);
        m.tri(p(.205f,.444f,.016f),p(.293f,.71f,.016f),p(.390f,.552f,.016f),c1,6.f);
        m.tri(p(.325f,.670f,.016f),p(.416f,.813f,.016f),p(.500f,.665f,.016f),nacre,6.f);
    };
    for(float z:{30.1f,35.2f,42.7f,46.5f,51.5f,55.1f}){
        porcelain(-5.4f,z,false);porcelain(5.4f,z,true);
    }
}

inline float archiveCastGround(float x,float z);
inline void appendArchiveEntry126(Mesh& m){
    const ArchiveGallery121::Masonry masonry{m};
    const V ink=rgb(42,57,76),stone=rgb(79,91,112),limestone=rgb(140,143,146),
        weather=rgb(103,122,135),copper=rgb(133,107,84),weed=rgb(69,96,105);
    const auto renderedGround=[](float x,float z){return archiveCastGround(x,z);};
    // The metal return handle stays on the far corner of the lift. The open
    // aisle no longer contains a tower prop between the lens and the player.
    {
        const float x=ArchiveLiftUpper.x+1.53f,z=ArchiveLiftUpper.z-.89f;
        const float y=renderedGround(x,z);
        const auto layer=[&](float xw,float zw,float bottom,float top,V colour){
            masonry.box(x-xw,x+xw,y+bottom,y+top,z-zw,z+zw,colour);
        };
        layer(.231f,.177f,-.17f,.061f,ink);
        layer(.186f,.151f,.048f,.148f,copper);
        layer(.129f,.100f,.142f,.868f,weather);
        layer(.164f,.132f,.851f,.912f,limestone);
        layer(.205f,.166f,.906f,1.058f,ink);
        layer(.209f,.168f,1.054f,1.078f,copper);
        layer(.104f,.087f,1.075f,1.160f,rgb(244,189,115));
        for(float side:{-1.f,1.f}){
            const float gx=x+side*.214f;
            masonry.box(gx-.023f,gx+.023f,y+.942f,y+1.25f,z-.032f,z+.032f,copper);
        }
        masonry.box(x-.237f,x+.237f,y+1.23f,y+1.293f,z-.044f,z+.044f,limestone);
        masonry.box(x-.149f,x+.149f,y+1.224f,y+1.30f,z-.047f,z+.047f,copper);
    }
    // Two low skirts cover the exposed grid cliff. Their coping starts
    // outside the walk limit; the entrance itself stays completely open.
    for(float side:{-1.f,1.f}){
        const float first=-31.65f,last=side<0.f?-3.55f:-4.92f;
        const int blocks=24;
        const auto profile=[&](float z,float offset,float high){
            const float boundary=archiveWidth(z);
            const float span=.86f+.14f*smooth((z-first)/3.2f)-
                .38f*smooth((z-(last-3.42f))/3.42f);
            const float reach=-.169f+span*(offset+.169f);
            const float foot=WATER-.53f;
            const float deck=renderedGround(side*(boundary-.169f),z)+.009f;
            return V{side*(boundary+reach),mix(foot,deck,high),z};
        };
        const auto fold=[&](float a,float b,float d0,float h0,float d1,float h1,V c,float mat=0.f){
            const V p=profile(a,d0,h0),q=profile(b,d0,h0),r=profile(b,d1,h1),s=profile(a,d1,h1);
            if(side>0.f)m.quad(q,p,s,r,c,mat);else m.quad(p,q,r,s,c,mat);
        };
        const auto section=[&](float z,float d0,float h0,float d1,float h1,V c){
            const V p=profile(z,d0,h0),q=profile(z,d1,h1);
            m.quad(p,q,q+V{side*.12f,.019f,0},p+V{side*.12f,.019f,0},c);
        };
        for(int i=0;i<blocks;++i){
            const float a=mix(first,last,float(i)/blocks),b=mix(first,last,float(i+1)/blocks);
            const uint32_t key=6521u+uint32_t(i)*29u+(side>0.f?89u:0u);
            const V shale=mix(stone,weather,.11f+.49f*rand01(key));
            const V ledge=mix(weather,limestone,.32f+.35f*rand01(key+1));
            // Dark foot bonded under the surface; alternating pale courses and
            // inset seams replace a uniform jagged wall when seen from the door.
            fold(a,b,1.56f,0.f,1.50f,.149f,ink,18.f);
            fold(a,b,1.50f,.149f,1.29f,.22f,weed,18.f);
            fold(a,b,1.29f,.22f,1.20f,.35f,shale);
            fold(a,b,1.20f,.35f,1.05f,.355f,weather);
            fold(a,b,1.05f,.355f,1.08f,.615f,shale);
            fold(a,b,1.08f,.615f,.97f,.621f,ink);
            fold(a,b,.97f,.621f,.82f,.82f,ledge*.81f);
            fold(a,b,.82f,.82f,.62f,.831f,ledge);
            fold(a,b,.62f,.831f,.58f,.938f,ledge*.90f);
            fold(a,b,.58f,.938f,.46f,.952f,ledge);
            fold(a,b,.46f,.952f,.43f,.988f,limestone);
            fold(a,b,.43f,.988f,-.169f,1.f,ledge);
            if(i%2==0){
                const float z=mix(a,b,.14f+.44f*rand01(key+2));
                const float t=std::min(b,z+.072f+(i%3)*.018f);
                fold(z,t,1.098f,.383f,1.11f,.594f,ink);
                fold(z+.032f,t+.021f,.925f,.69f,.864f,.807f,weather*.77f);
            }
            if(i%4!=1){
                const float z=mix(a,b,.09f+.28f*rand01(key+7)),t=mix(a,b,.63f+.20f*rand01(key+8));
                fold(z,t,1.365f,.201f,1.324f,.225f,weed*.86f);
                fold(z+.075f,t-.045f,.835f,.818f,.786f,.827f,limestone*.88f);
            }
        }
        for(float end:{first,last}){
            // Stone returns are back against the platform, not dead faces
            // hanging off the last strip.
            const V a=profile(end,-.169f,1.f),b=profile(end,.43f,.988f);
            const V c=profile(end,1.56f,0.f),d{a.x,WATER-.53f,end};
            m.quad(a,b,c,d,stone,18.f);
            section(end,.43f,.988f,1.18f,.35f,weather);
        }
        // Put the original entrance arch back onto the floor at its two
        // existing ends. The narrow footing is within the old arch's outline.
        const float z=-10.5f;
        const float archTop=archiveTerrain(0.f,z);
        const float x0=side*9.315f,x1=side*9.586f;
        const float base=std::min(renderedGround(x0,z+.006f),
            std::min(renderedGround(x1,z+.014f),renderedGround(x1,z+.308f)))-.05f;
        if(archTop>base+.065f){
            masonry.box(x0,x1,base,archTop+.03f,z+.008f,z+.309f,limestone);
            masonry.box(side*9.302f,side*9.594f,archTop-.069f,archTop+.021f,
                        z+.003f,z+.314f,copper);
        }
    }
}
inline void appendArchiveWater126(Mesh& m){
    // Only the shallows need depth samples. Outside, keep one continuous
    // archive sea material instead of changing the wave pattern across z=5.
    const V still=rgb(72,110,131),up{0,1,0};
    constexpr float l=-38.f,r=38.f,a=-44.f,b=5.f;
    const auto outer=[&](float x0,float x1,float z0,float z1){
        m.quad({x0,WATER,z0},{x0,WATER,z1},{x1,WATER,z1},{x1,WATER,z0},still,134.f);
        for(size_t k=m.vertices.size()-6;k<m.vertices.size();++k)m.vertices[k].u=2.8f;
    };
    outer(-81.f,81.f,-59.f,a);outer(-81.f,81.f,b,118.f);
    outer(-81.f,l,a,b);outer(r,81.f,a,b);
    const auto sample=[&](float x,float z){
        const float localDepth=std::clamp(.40f*(std::abs(x)-archiveWidth(z)-.90f)
                              +.13f*std::max(0.f,WATER-archiveTerrain(x,z)),0.f,2.8f);
        return Vertex{{x,WATER,z},up,still,134.f,0.f,localDepth,0.f};
    };
    constexpr int cols=44,rows=27;
    for(int j=0;j<rows;++j)for(int i=0;i<cols;++i){
        const float x0=mix(l,r,float(i)/cols),x1=mix(l,r,float(i+1)/cols);
        const float z0=mix(a,b,float(j)/rows),z1=mix(a,b,float(j+1)/rows);
        const auto p=sample(x0,z0),q=sample(x0,z1),s=sample(x1,z1),t=sample(x1,z0);
        m.vertices.insert(m.vertices.end(),{p,q,s,p,s,t});
    }
}

// Only draw this seaward extension from inside the archive ring. The
// moving lift must keep its view down into the actual lower district.
inline void appendArchiveSouth127(Mesh& m){
    const auto sea127=[&](float x0,float x1,float z0,float z1){
        m.quad({x0,WATER,z0},{x0,WATER,z1},{x1,WATER,z1},{x1,WATER,z0},rgb(72,110,131),134.f);
        for(size_t k=m.vertices.size()-6;k<m.vertices.size();++k)m.vertices[k].u=2.8f;
    };
    sea127(-415.f,415.f,-422.f,-59.f);
    sea127(-415.f,-81.f,-59.f,5.f);
    sea127(81.f,415.f,-59.f,5.f);
    for(float side130:{-1.f,1.f}){
        const float x0130=side130<0?-415.f:81.f,x1130=side130<0?-81.f:415.f;
        sea127(x0130,x1130,5.f,118.f);
        sea127(x0130,x1130,118.f,720.f);
    }
    const ArchiveGallery121::Masonry a127{m};
    const V ink=rgb(47,55,73),grey=rgb(88,104,123),cap=rgb(142,148,148),
        brass=rgb(172,127,78),lamp=rgb(252,193,105),oxide=rgb(86,124,132);
    // End of the old platform, entirely past the southern traversal limit.
    // Let the eye see the lower quays through separated open bronze rails.
    for(int k=-5;k<=5;++k){
        const float x=1.88f*k,z=-31.53f;
        const float top=archiveCastGround(x,z);
        a127.box(x-.941f,x+.941f,WATER-.31f,top+.062f,z-.43f,z+.08f,grey);
        a127.box(x-.942f,x+.942f,top+.03f,top+.131f,z-.47f,z+.11f,cap);
        a127.box(x-.084f,x+.084f,top+.072f,top+.92f,z-.133f,z+.043f,ink);
        a127.box(x-.10f,x+.10f,top+.80f,top+.91f,z-.15f,z+.06f,brass);
        if(k<5){
            const float next=archiveCastGround(x+1.88f,z);
            for(float v:{.38f,.85f}){
                const V u{x,top+v,z-.06f},w{x+1.88f,next+v,z-.06f},rise{0,.048f,0};
                m.quad(u,w,w+rise,u+rise,v>.6f?brass:oxide);
                m.quad(u+rise,w+rise,w+rise+V{0,0,.060f},u+rise+V{0,0,.060f},cap);
            }
        }
    }
    // A working tidal aqueduct, receding behind the lift rather than a
    // second skyline pasted into the lens. Every support sinks below water.
    for(int k=-2;k<=7;++k){
        const float x=float(k)*7.7f+11.f,z=-55.9f;
        const float span=k<1?3.43f:k<5?4.31f:5.24f;
        if(k!=3){
            a127.box(x-3.86f,x+3.86f,span-.53f,span+.18f,z-1.35f,z+.56f,ink);
            a127.box(x-3.85f,x+3.85f,span+.08f,span+.29f,z-.63f,z+.65f,grey);
            a127.box(x-3.83f,x+3.83f,span+.21f,span+.25f,z+.64f,z+.67f,brass);
        }
        const float p=x-3.85f;
        const float crest=span+(k==3||k==4?2.38f:.60f);
        a127.box(p-.65f,p+.65f,WATER-.8f,crest,z-1.15f,z+.51f,grey);
        a127.box(p-.86f,p+.86f,WATER-.35f,WATER+.86f,z-1.39f,z+.68f,ink);
        a127.box(p-.79f,p+.79f,crest-.10f,crest+.14f,z-1.23f,z+.64f,oxide);
        if(k==3||k==4||k==0){
            a127.box(p-.29f,p+.29f,crest+.12f,crest+.89f,z-.46f,z+.29f,lamp,2.f);
            a127.box(p-.56f,p+.56f,crest+.89f,crest+1.10f,z-.64f,z+.47f,ink);
        }
    }
    // Two dark headlands leave a distant channel deliberately open in
    // between. A salt shelf and its weathered crown share the same contour.
    for(int n=0;n<2;++n){
        const float west=n==0?-115.f:81.f,east=n==0?58.f:232.f;
        const auto crest127=[&](int i,float h){
            const float t=float(i)/17.f;
            const float height=(n==0?14.9f:18.2f)*std::sin(PI*t)*
                (.47f+.32f*rand01(381u+uint32_t(7*i+n))+.18f*std::cos(t*17.f));
            const float z=-112.f+12.f*std::sin(t*6.f+1.7f*n)+5.f*(1.f-h);
            return V{mix(west,east,t),WATER-.52f+height*h,z};
        };
        for(int i=0;i<17;++i){
            m.quad(crest127(i,.0f),crest127(i+1,0.f),crest127(i+1,.82f),crest127(i,.82f),rgb(57,65,90));
            m.quad(crest127(i,.82f),crest127(i+1,.82f),crest127(i+1,1.f),crest127(i,1.f),rgb(92,92,117));
        }
    }
}
// Give the split relay its own grounded pedestal and paired receiver
// wheels. Its two headings carry the same counterweight as the hall rack.
inline void appendArchiveReceiver127(Mesh& m){
    const auto& stop127=relayStops()[1];
    const float x=stop127.x,z=stop127.z,y=archiveCastGround(x,z);
    const ArchiveGallery121::Masonry arch127{m};
    const V dark=rgb(52,59,76),tide=rgb(72,112,123),leaf=rgb(166,149,125),edge=rgb(200,149,83);
    const auto box=[&](float dx,float w,float bottom,float top,float depth,V color){
        arch127.box(x+dx-w,x+dx+w,y+bottom,y+top,z-depth,z+depth,color);
    };
    box(0,1.42f,-.38f,.12f,.72f,dark);
    box(0,1.36f,.084f,.24f,.67f,leaf);
    box(0,1.21f,.22f,1.23f,.51f,tide);
    box(0,1.31f,1.20f,1.33f,.60f,edge);
    for(float side:{-1.f,1.f}){
        const float dx=.61f*side;
        box(dx,.33f,1.29f,2.25f,.17f,dark);
        box(dx,.086f,1.45f,2.14f,.34f,edge);
        box(side*1.137f,.046f,.25f,1.25f,.546f,leaf);
        const auto rim=[&](int i,float r,float offset){
            const float a=static_cast<float>(i)*PI/12.f;
            return V{x+dx+r*std::cos(a),y+1.94f+r*std::sin(a),z+offset};
        };
        for(int i=0;i<24;++i){
            m.quad(rim(i,.53f,-.26f),rim(i+1,.53f,-.26f),rim(i+1,.53f,.27f),rim(i,.53f,.27f),tide);
            for(float front:{-.26f,.27f}){
                m.quad(rim(i,.54f,front),rim(i+1,.54f,front),rim(i+1,.39f,front),rim(i,.39f,front),i%3?edge:leaf);
                if(i%6==0)m.quad(rim(i,.4f,front),rim(i+1,.4f,front),rim(i+1,.06f,front),rim(i,.06f,front),leaf);
            }
        }
    }
}
// A last collection window on the seaward side of the path. The fixed
// porch stands beyond the walking boundary. An inset brass rail, not a
// second invisible counter, joins it to the existing interaction point.
inline void appendLastPost131(Mesh& m){
    const auto& mail131=archiveStops()[6];
    const float base131=archiveCastGround(mail131.x,mail131.z),z131=mail131.z;
    const float x131=archiveWidth(z131)+1.33f;
    const ArchiveGallery121::Masonry post131{m};
    const V iron131=rgb(50,52,74),slate131=rgb(71,71,91),red131=rgb(135,60,51),
        tile131=rgb(175,89,61),trim131=rgb(196,147,83),ivory131=rgb(231,198,148),
        dim131=rgb(75,62,66),sun131=rgb(255,179,91),glass131=rgb(121,89,77);
    const auto box131=[&](float a131,float b131,float y0131,float y1131,
                          float back131,float face131,V tint131,float mat131=115.f){
        post131.box(x131+a131,x131+b131,base131+y0131,base131+y1131,z131+back131,z131+face131,tint131,mat131);
    };
    // Two pilings and a landing, with the old waterline still visible.
    for(float shore131:{-2.12f,2.12f}){
        box131(-.63f,1.92f,WATER-base131-1.f,-.44f,shore131-.30f,shore131+.30f,iron131);
        box131(-.75f,2.04f,WATER-base131+.10f,WATER-base131+.55f,shore131-.39f,shore131+.39f,slate131);
        box131(-.77f,2.06f,-1.33f,-1.17f,shore131-.4f,shore131+.4f,trim131);
    }
    box131(-1.04f,2.49f,-.76f,-.10f,-2.75f,2.75f,slate131);
    box131(-1.08f,2.54f,-.22f,-.12f,-2.83f,2.83f,trim131);
    box131(-.08f,2.17f,-.10f,3.07f,-2.35f,2.35f,red131);
    box131(-.14f,-.07f,.97f,2.81f,-2.04f,2.04f,dim131);
    box131(-.44f,.10f,.91f,1.07f,-2.41f,2.41f,trim131);
    box131(-.41f,.11f,.81f,.93f,-2.39f,2.39f,iron131);
    // Empty letter slot below a wall of irregularly lit pigeonholes.
    for(int row131=0;row131<3;++row131)for(int col131=0;col131<7;++col131){
        const float slot131=-1.92f+.56f*float(col131);
        const float lip131=1.28f+.48f*float(row131);
        const bool late131=(row131==1&&(col131==0||col131==4))||(row131==2&&col131==6);
        box131(-.19f,-.145f,lip131,lip131+.403f,slot131,slot131+.489f,
               late131?sun131:glass131,late131?2.f:115.f);
        if((row131+col131)%3!=1){
            box131(-.22f,-.19f,lip131+.02f,lip131+.19f,slot131+.054f,slot131+.42f,
                row131==1?trim131:ivory131);
            box131(-.243f,-.216f,lip131+.072f,lip131+.136f,slot131+.175f,slot131+.287f,red131);
        }
    }
    box131(-.21f,-.07f,.32f,.70f,-.89f,.89f,trim131);
    box131(-.24f,-.20f,.42f,.59f,-.80f,.80f,iron131);
    for(float postZ131:{-2.28f,2.28f}){
        box131(-.31f,.09f,-.11f,3.01f,postZ131-.125f,postZ131+.125f,iron131);
        for(float band131:{.02f,.74f,2.62f,2.9f})
            box131(-.37f,.16f,band131,band131+.083f,postZ131-.16f,postZ131+.16f,trim131);
        box131(-.49f,-.30f,1.68f,2.32f,postZ131-.087f,postZ131+.087f,sun131,2.f);
    }
    for(int leaf131=0;leaf131<15;++leaf131){
        const float e131=-2.85f+.38f*float(leaf131);
        const float up131=3.06f+.045f*float(std::max(0,std::abs(leaf131-7)-3));
        const V a131{x131-1.12f,base131+up131,z131+e131},b131=a131+V{0,0,.394f};
        const V ridge131{1.91f,.90f,0};
        m.quad(a131,b131,b131+ridge131,a131+ridge131,leaf131%3?red131:tile131,115.f);
        m.quad(a131+ridge131,b131+ridge131,b131+V{3.70f,0,0},a131+V{3.70f,0,0},red131,115.f);
        box131(-1.13f,-1.02f,up131-.15f,up131+.02f,e131,e131+.40f,trim131);
        box131(.70f,.92f,up131+.81f,up131+.97f,e131,e131+.40f,iron131);
    }
    // A pair of flush guide strips and a folded-envelope tessellation.
    const auto at131=[&](float x0131,float z0131,float rise131){
        const float u131=mail131.x+x0131,v131=z131+z0131;
        return V{u131,archiveCastGround(u131,v131)+rise131,v131};
    };
    for(int step131=0;step131<12;++step131){
        const float a131=.74f+step131*.47f,b131=a131+.445f;
        for(float rail131:{-.137f,.137f})
            m.quad(at131(a131,rail131,.048f),at131(a131,rail131+.061f,.048f),
                at131(b131,rail131+.061f,.048f),at131(b131,rail131,.048f),step131%3?trim131:red131);
    }
    const V a131=at131(-.56f,-.37f,.058f),b131=at131(-.56f,.37f,.058f),
            c131=at131(.56f,.37f,.058f),d131=at131(.56f,-.37f,.058f),point131=at131(0,-.13f,.06f);
    m.tri(a131,b131,point131,trim131);m.tri(b131,c131,point131,ivory131);
    m.tri(c131,d131,point131,trim131);m.tri(d131,a131,point131,tile131);
}
// The tide-weather reader projects from the cliff, leaving the original
// reading spot open. The frost-glazed slit faces the player, not the sea.
inline void appendWeather131(Mesh& m){
    const auto& stop131=archiveStops()[5];
    const float rim131=archiveWidth(stop131.z),soil131=archiveCastGround(stop131.x,stop131.z);
    const float face131=-rim131-.38f;
    struct WeatherJoinery131 {
        Mesh& mesh131;
        void beam(V a131,V b131,float width131,float depth131,V color131)const{
            const V axis131=unit(b131-a131);
            const V aSide131=std::abs(axis131.y)>.999f?V{1,0,0}:unit(cross({0,1,0},axis131));
            const V side131=aSide131*width131,other131=cross(axis131,aSide131)*depth131;
            const V crossSection131[]={V{}-side131-other131,side131-other131,side131+other131,other131-side131};
            for(int j131=0;j131<4;++j131){
                const V p131=crossSection131[j131],q131=crossSection131[(j131+1)%4];
                mesh131.quad(a131+p131,a131+q131,b131+q131,b131+p131,color131);
            }
            mesh131.quad(a131+crossSection131[3],a131+crossSection131[2],a131+crossSection131[1],a131+crossSection131[0],color131);
            mesh131.quad(b131+crossSection131[0],b131+crossSection131[1],b131+crossSection131[2],b131+crossSection131[3],color131);
        }
        void block(V mid131,float w131,float h131,float d131,V color131)const{
            beam(mid131-V{0,h131,0},mid131+V{0,h131,0},w131,d131,color131);
        }
    };
    const WeatherJoinery131 metal131{m};
    const V blue131=rgb(47,98,131),ink131=rgb(27,45,65),porcelain131=rgb(188,217,217);
    const V nickel131=rgb(120,160,172),light131=rgb(153,219,231),slate131=rgb(73,112,137);
    const auto q131=[&](float d131,float h131,float z131){return V{face131+d131,soil131+h131,stop131.z+z131};};
    // Seaward supports carry a cantilevered gauge bay, not a freestanding kiosk.
    for(float z131:{-1.52f,1.52f}){
        const V root131=q131(-1.03f,0,z131);
        const V bed131{root131.x,archiveCastGround(root131.x,root131.z),root131.z};
        metal131.beam(bed131,q131(-1.03f,2.91f,z131),.175f,.145f,ink131);
        metal131.beam(q131(-1.03f,-.87f,z131),q131(.115f,.13f,z131),.102f,.095f,nickel131);
        metal131.block(q131(-.88f,.19f,z131),.56f,.092f,.151f,nickel131);
    }
    metal131.block(q131(-.51f,.18f,0),.72f,.13f,1.78f,ink131);
    metal131.block(q131(-.66f,1.42f,0),.49f,1.11f,1.63f,blue131);
    metal131.block(q131(-.345f,1.54f,0),.3f,.92f,1.43f,ink131);
    metal131.block(q131(-.32f,2.57f,0),.90f,.106f,1.9f,blue131);
    metal131.block(q131(-.28f,2.48f,0),.845f,.045f,1.825f,porcelain131);
    metal131.block(q131(.082f,.58f,0),.128f,.056f,1.42f,nickel131);
    // A long icy glazed band, three porcelain pressure pipes and a paper
    // roll make the booth legible as a weather instrument from the path.
    m.quad(q131(-.034f,.84f,-1.337f),q131(-.034f,2.32f,-1.337f),q131(-.034f,2.32f,1.337f),
        q131(-.034f,.84f,1.337f),rgb(31,61,81));
    for(float z131:{-1.42f,1.42f}){
        metal131.beam(q131(.018f,.58f,z131),q131(.018f,2.48f,z131),.106f,.085f,nickel131);
        metal131.block(q131(.025f,2.22f,z131),.113f,.052f,.108f,porcelain131);
    }
    for(int k131=0;k131<3;++k131){
        const float z131=-1.03f+.38f*float(k131),mark131=.58f+.17f*float(k131);
        metal131.beam(q131(.004f,1.02f,z131),q131(.004f,2.08f,z131),.052f,.063f,slate131);
        metal131.beam(q131(.052f,1.09f,z131),q131(.052f,1.07f+mark131,z131),.036f,.043f,light131);
        for(int tick131=0;tick131<6;++tick131){
            const float h131=1.08f+.177f*float(tick131);
            metal131.beam(q131(.062f,h131,z131+.042f),q131(.062f,h131,z131+(tick131%2?.105f:.14f)),
                .016f,.012f,porcelain131);
        }
        metal131.block(q131(.034f,2.08f,z131),.071f,.039f,.073f,nickel131);
        metal131.block(q131(.021f,1.02f,z131),.072f,.049f,.074f,porcelain131);
    }
    metal131.beam(q131(.026f,2.09f,.32f),q131(.026f,2.09f,1.09f),.105f,.098f,nickel131);
    metal131.beam(q131(.029f,2.09f,.41f),q131(.029f,2.09f,1.f),.115f,.105f,porcelain131);
    m.quad(q131(.148f,2.065f,.421f),q131(.148f,2.065f,.997f),q131(.052f,1.105f,.997f),
        q131(.052f,1.105f,.421f),rgb(215,229,219));
    for(int grid131=0;grid131<4;++grid131){
        const float z131=.482f+.147f*float(grid131);
        metal131.beam(q131(.151f,2.031f,z131),q131(.065f,1.174f,z131),.010f,.010f,nickel131);
    }
    float last131=1.7f;
    for(int seg131=0;seg131<7;++seg131){
        const float a131=.44f+.077f*float(seg131),b131=a131+.077f;
        const float next131=1.65f+.185f*std::sin(float(seg131)*1.31f)+.019f*float(seg131);
        metal131.beam(q131(.16f-.09f*(2.065f-last131),last131,a131),
            q131(.16f-.09f*(2.065f-next131),next131,b131),.016f,.017f,blue131);
        last131=next131;
    }
    metal131.beam(q131(-.046f,2.298f,-1.28f),q131(-.046f,2.298f,1.28f),.046f,.041f,light131);
    // Low profile seam: it follows the rendered ground and ends short of
    // the original interaction feet, not a fence, arrow or new hit surface.
    const float inner131=stop131.x-.53f,outer131=-rim131+.70f;
    for(int seg131=0;seg131<9;++seg131){
        const float a131=mix(outer131,inner131,float(seg131)/9.f);
        const float b131=mix(outer131,inner131,float(seg131+1)/9.f)-.022f;
        const auto ground131=[&](float x131,float z131){return V{x131,archiveCastGround(x131,z131)+.034f,z131};};
        for(float offset131:{-.15f,.15f}){
            const float z131=stop131.z+.31f+offset131;
            m.quad(ground131(a131,z131-.048f),ground131(a131,z131+.048f),
                ground131(b131,z131+.048f),ground131(b131,z131-.048f),seg131%3==0?porcelain131:blue131);
        }
        if(seg131%2!=0)continue;
        m.quad(ground131(a131+.06f,stop131.z+.12f),ground131(a131+.06f,stop131.z+.5f),
            ground131(a131+.112f,stop131.z+.5f),ground131(a131+.112f,stop131.z+.12f),nickel131);
    }
}
inline void appendSeaThreshold134(Mesh& m){
    // Keep the old arch position and the entire accessible apron. Its feet
    // now carry down into the water-facing stone, not into open air.
    const ArchiveGallery121::Masonry seam134{m};
    const V footing134=rgb(53,63,76),damp134=rgb(75,86,98),iron134=rgb(78,83,98),
        dry134=rgb(130,139,145),salt134=rgb(165,170,155),bronze134=rgb(157,121,78);
    constexpr float z134=91.f;
    const float sill134=archiveTerrain(0,z134);
    for(float side134:{-1.f,1.f}){
        const float shoe134=13.78f;
        const auto block134=[&](float a134,float b134,float low134,float high134,float front134,float far134,V tint134,float mat134=0.f){
            seam134.box(side134*(shoe134+a134),side134*(shoe134+b134),low134,high134,z134+front134,z134+far134,tint134,mat134);
        };
        block134(-.74f,.75f,WATER-1.18f,sill134-.64f,-.74f,.92f,footing134);
        block134(-.78f,.77f,WATER+.09f,WATER+.29f,-.771f,.939f,damp134);
        block134(-.782f,.768f,WATER+.297f,WATER+.355f,-.773f,.941f,salt134,6.f);
        block134(-.59f,.613f,sill134-.68f,sill134+.11f,-.49f,.658f,iron134);
        block134(-.645f,.668f,sill134-.20f,sill134-.071f,-.532f,.708f,dry134);
        block134(-.627f,.65f,sill134-.068f,sill134+.017f,-.519f,.691f,bronze134);
    }
    // Wet stone is drawn on the same two triangles as the actual deck, with
    // no wedge or information-bearing decoration across the walking lane.
    constexpr float pitch134=1.25f;
    for(int iz134=91;iz134<105;++iz134)for(int ix134=39;ix134<57;++ix134){
        const float x134=-60.f+pitch134*float(ix134),zFloor134=-38.f+pitch134*float(iz134);
        const float center134=std::abs(x134+.5f*pitch134),zCenter134=zFloor134+.5f*pitch134;
        if(center134>archiveWidth(zCenter134)-.65f)continue;
        const auto at134=[&](float u134,float v134,float dy134){
            const float px134=x134+u134*pitch134,pz134=zFloor134+v134*pitch134;
            return V{px134,archiveCastGround(px134,pz134)+dy134,pz134};
        };
        // Thin, flush contrast at the old threshold. Split it at the tile
        // diagonal so the line cannot bridge over a slope change.
        if(iz134==99&&center134<8.3f){
            const auto strip134=[&](float low134,float high134,float lift134,V tint134){
                const V left134=at134(.014f,low134,lift134),leftHigh134=at134(.014f,high134,lift134);
                const V diag134=at134(low134,low134,lift134),diagHigh134=at134(high134,high134,lift134);
                const V right134=at134(.987f,low134,lift134),rightHigh134=at134(.987f,high134,lift134);
                m.quad(left134,leftHigh134,diagHigh134,diag134,tint134,14.f);
                m.quad(diag134,diagHigh134,rightHigh134,right134,tint134,14.f);
            };
            strip134(.36f,.62f,.025f,damp134);
            strip134(.36f,.412f,.031f,salt134);
            strip134(.575f,.622f,.031f,bronze134);
        }
    }
}
inline Mesh makeArchive(){
    Mesh m;
    constexpr float left=-60.f,front=-38.f,step=1.25f;
    const auto tile=[](float x,float z){return V{x,archiveTerrain(x,z),z};};
    for(int j=0;j<113;j++)for(int i=0;i<96;i++){
        const float x=left+i*step,z=front+j*step;
        const bool walkway=std::abs(x)<4.7f||(z>12&&z<29)||(z>53&&std::abs(x)<15);
        const V base=walkway?rgb(168,148,169):rgb(79,83,122);
        const V stone=mix(base,rgb(242,186,125),.15f+.23f*noise(x*.67f,z*.47f));
        m.quad(tile(x,z),tile(x,z+step),tile(x+step,z+step),tile(x+step,z),stone,14);
        // Retained stone, not an opaque blue overlay. Saltwater settles into
        // three different lee pockets; the primary walking line stays dry.
        if(z>=73.f&&z<94.f&&x>=-14.f&&x<14.f){
            for(size_t n=m.vertices.size()-6;n<m.vertices.size();++n){
                auto& vert=m.vertices[n];
                const float px=vert.pos.x,pz=vert.pos.z;
                const float bank=smooth((std::abs(px)-4.9f)/1.8f)
                                *smooth((archiveWidth(pz)-std::abs(px)-.3f)/1.5f);
                if(bank<=0.f)continue;
                const auto pocket=[&](float cx,float cz,float rx,float rz,float lean){
                    const float v=(pz-cz)/rz;
                    const float u=(px-cx)/rx-lean*v;
                    return 1.f-u*u-v*v;
                };
                const float field=std::max(pocket(-8.4f,80.8f,3.0f,3.9f,-.28f),
                    std::max(pocket(-9.9f,89.5f,2.35f,2.8f,.38f),
                             pocket(8.5f,85.5f,3.1f,4.8f,.40f)));
                const float damp=bank*smooth((field+.12f)/.95f);
                const float rind=bank*smooth((field+.23f)/.34f)
                                *(1.f-smooth((field-.04f)/.36f))
                                *smooth(.5f+.5f*std::sin(.73f*pz+.39f*px));
                vert.color=mix(vert.color,rgb(108,106,113),.58f*damp);
                vert.color=mix(vert.color,rgb(206,189,171),.20f*rind);
            }
        }
    }
    appendArchiveMasts(m,left,front,step);
    appendArchiveAisles122(m,left,front,step);
    appendStacks118(m);
    appendSeaGallery118(m);
    appendSeaThreshold134(m);
    appendArchiveEntry126(m);
    appendArchiveReceiver127(m);
    appendWeather131(m);
    appendLastPost131(m);
    appendArchiveWater126(m);
    for(float z:{-10.5f,43.f,62.f,91.f}){
        const float center=archiveTerrain(0,z);
        const float radius=z>54?14.f:z<0?9.6f:21.f;
        const float rise=z>54?12.5f:z<0?8.3f:16.f;
        const bool broken=z<53;
        auto arch=[&](float a,float inset,float offset){
            return V{std::cos(a)*(radius-inset),center+std::sin(a)*(rise-inset),z+offset};
        };
        for(int part=0;part<46;part++){
            if(broken&&((part>=17&&part<=21)||part==4))continue;
            const float a=float(part)*PI/46,b=float(part+1)*PI/46;
            const float thick=.66f+.26f*std::sin(a);
            const V outer=arch(a,0,0),outerNext=arch(b,0,0);
            const V inner=arch(a,thick,0),innerNext=arch(b,thick,0);
            m.quad(inner,innerNext,outerNext,outer,rgb(203,190,207),6);
            m.quad(inner+V{0,0,.32f},innerNext+V{0,0,.32f},
                   outerNext+V{0,0,.32f},outer+V{0,0,.32f},rgb(145,134,164),6);
            m.quad(inner,inner+V{0,0,.32f},innerNext+V{0,0,.32f},innerNext,rgb(63,59,99),6);
            m.quad(outer,outerNext,outerNext+V{0,0,.32f},outer+V{0,0,.32f},rgb(74,71,113),6);
            if(part%3!=2)m.quad(arch(a,.37f,-.017f),arch(b,.37f,-.017f),
                               arch(b,.43f,-.017f),arch(a,.43f,-.017f),rgb(229,174,107),2);
        }
    }
    return m;
}
// Recessed service tracks on the same +.17 m paving as the canal walks.
// No raised barrier across a playable plate or between the pump and breaker.
inline void appendDawnPumps(Mesh& m){
    const V iron=rgb(47,61,83),brass=rgb(192,147,95),enamel=rgb(103,132,151);
    const V west=dawnFeedPoint(0,0),receiver=dawnFeedPoint(0,1),east=dawnFeedPoint(1,0);
    auto deck=[](V p,float lift){
        p.y=floorAt(3,p.x,p.z)+lift;
        return p;
    };
    // u is distance along the feed or fraction of a turn. v separates
    // the glass gauge from the running lights on the same circuit.
    auto tag=[&](float u,float v){
        for(size_t k=m.vertices.size()-6;k<m.vertices.size();++k){
            m.vertices[k].u=u;m.vertices[k].v=v;
        }
    };
    const V axial=unit({receiver.x-west.x,0,receiver.z-west.z}),side{-axial.z,0,axial.x};
    const V start=west+axial*.93f,end=receiver-axial*.53f;
    for(int j=0;j<36;++j){
        const V a=mix(start,end,j/36.f),b=mix(start,end,(j+1)/36.f);
        auto lane=[&](float lo,float hi,float h0,float h1,V tint,float mat=0){
            m.quad(deck(a+side*lo,h0),deck(a+side*hi,h1),deck(b+side*hi,h1),deck(b+side*lo,h0),tint,mat);
        };
        const V collar=j%6==0?brass:enamel;
        lane(-.29f,-.22f,-.06f,.204f,iron);
        lane(-.22f,-.12f,.204f,.232f,collar);
        lane(-.12f,.12f,.232f,.232f,dawnFeedTint(0),101);
        tag((j+.5f)/36.f,0);
        lane(.12f,.22f,.232f,.204f,collar);
        lane(.22f,.29f,.204f,-.06f,iron);
        if(j%6==3){
            for(int s:{-1,1}){
                const V wing=side*(.19f*s);
                m.quad(deck(a+wing,.246f),deck(a+wing+axial*.092f,.246f),
                       deck(b+axial*.092f,.246f),deck(b,.246f),rgb(236,225,182));
            }
        }
    }
    auto dial=[&](V at,float radius,int circuit){
        const bool plate=circuit==102||circuit==103;
        const V glass=dawnFeedTint(circuit==101?0:1);
        constexpr int cuts=32;
        auto axis=[](float turn){return V{std::sin(2*PI*turn),0,std::cos(2*PI*turn)};};
        for(int j=0;j<cuts;++j){
            const float startTurn=float(j)/cuts,endTurn=float(j+1)/cuts;
            const V a=axis(startTurn)*radius,b=axis(endTurn)*radius;
            auto band=[&](float inner,float outer,float h0,float h1,V color,float mat=0){
                m.quad(deck(at+a*inner,h0),deck(at+a*outer,h1),
                       deck(at+b*outer,h1),deck(at+b*inner,h0),color,mat);
                if(mat)tag((startTurn+endTurn)*.5f,1);
            };
            band(.965f,1.f,.223f,-.1f,iron);
            band(.88f,.965f,.248f,.223f,j%4==0?brass:iron);
            band(.75f,.88f,.248f,.248f,glass,float(circuit));
            band(.67f,.75f,.207f,.248f,enamel);
            band(.28f,.67f,.215f,.207f,j%4==0?enamel:iron);
            band(.21f,.28f,.237f,.215f,brass);
            m.tri(deck(at,.241f),deck(at+a*.21f,.237f),deck(at+b*.21f,.237f),iron);
            if(plate){
                // Inner contact lamps identify the person or the playing echo.
                band(.48f,.60f,.222f,.222f,glass,float(circuit));
                tag((startTurn+endTurn)*.5f,0);
            }
        }
    };
    dial(west,1.12f,101);
    dial(receiver,.68f,101);
    dial(east,1.12f,104);
    for(int j=0;j<2;++j){
        const V at=dawnPlate(j);
        dial(at,1.4f,102+j);
        const V feed=unit({east.x-at.x,0,east.z-at.z}),flank{-feed.z,0,feed.x};
        const V a=at+feed*1.32f,b=east-feed*1.06f;
        m.quad(deck(a-flank*.12f,.192f),deck(a+flank*.12f,.192f),
               deck(b+flank*.12f,.192f),deck(b-flank*.12f,.192f),iron);
        m.quad(deck(a-flank*.052f,.209f),deck(a+flank*.052f,.209f),
               deck(b+flank*.052f,.209f),deck(b-flank*.052f,.209f),dawnFeedTint(1),float(102+j));
        for(int s:{-1,1}){
            const V rim=flank*(.12f*s);
            m.quad(deck(a+rim,-.06f),deck(a+rim,.192f),deck(b+rim,.192f),deck(b+rim,-.06f),brass);
        }
    }
}
inline void appendDawnHomeLights(Mesh& m);
inline void appendDawnSettledBank120(Mesh& m);
inline void appendDawnMooring94(Mesh& mesh);
inline void appendDawnSaddles96(Mesh& mesh,Mesh* walkBridge=nullptr);
// The aperture follows the folded bow. Its outside cheeks and inner
// tongue carry a boot while the bronze, pin and both sockets stay visible.
inline void appendDawnTread95(Mesh& mesh){
    using T=DawnTread95;
    const V iron=rgb(64,82,104),facing=rgb(86,115,129),lip=rgb(135,158,155);
    const V slot=rgb(39,51,72),bronze=rgb(170,120,82);
    const auto pt=[](float u,float v){
        const V c=T::origin();
        const float x=c.x+.8f*u-.6f*v,z=c.z+.6f*u+.8f*v;
        return V{x,T::crown(x,z),z};
    };
    const auto outline=[&](float d){
        const float a=T::halfU+d,b=T::halfV+d,cut=T::chamfer+.5f*d;
        const V drop{0,T::grade*d,0};
        return std::array<V,8>{pt(cut-a,-b)-drop,pt(a-cut,-b)-drop,pt(a,cut-b)-drop,
            pt(a,b-cut)-drop,pt(a-cut,b)-drop,pt(cut-a,b)-drop,pt(-a,b-cut)-drop,pt(-a,cut-b)-drop};
    };
    // Each band lies on the same incline, even at the four clipped corners.
    const auto bevel=[&](float outer,float inner,V paint,V corner){
        const auto a=outline(outer),b=outline(inner);
        for(size_t i=0;i<8u;++i){
            const size_t j=(i+1u)%8u;
            mesh.quad(a[i],b[i],b[j],a[j],i%2u?corner:paint);
        }
    };
    bevel(T::run,.32f,iron,facing);
    bevel(.32f,.29f,facing,bronze);
    bevel(.29f,.055f,iron,facing);
    bevel(.055f,0.f,lip,bronze);
    // A narrow bright rim transitions from the octagon to the slot surround.
    const auto ring=outline(0.f);
    const std::array<V,4> corners{pt(-.73f,-.42f),pt(.73f,-.42f),pt(.73f,.42f),pt(-.73f,.42f)};
    for(size_t i=0;i<4u;++i){
        const size_t j=(i+1u)%4u;
        mesh.quad(ring[2u*i],corners[i],corners[j],ring[2u*i+1u],facing);
        mesh.tri(ring[2u*i+1u],corners[j],ring[2u*j],bronze);
    }
    const auto face=[&](float lo,float hi,float back,float fore,V paint){
        mesh.quad(pt(lo,back),pt(lo,fore),pt(hi,fore),pt(hi,back),paint);
    };
    // Slot walls terminate inside the original bed. Face the open channel.
    const auto cheek=[&](V a,V b){
        const V drop{0,.155f,0};
        mesh.quad(a,b,b-drop,a-drop,slot);
    };
    face(-.73f,.73f,.318f,.42f,iron);
    face(-.518f,.518f,.225f,.318f,iron);
    cheek(pt(-.518f,.225f),pt(.518f,.225f));
    for(float s:{-1.f,1.f}){
        const auto side=[&](float a,float b,float c,float d){
            face(s<0?-b:a,s<0?-a:b,c,d,iron);
        };
        const auto wall=[&](float a,float b,float c,float d){
            const V p=pt(s*a,b),q=pt(s*c,d);
            if(s<0)cheek(q,p);else cheek(p,q);
        };
        side(.718f,.73f,-.006f,.318f);
        side(.55f,.73f,-.42f,-.006f);
        wall(.518f,.225f,.518f,.318f);
        wall(.518f,.318f,.718f,.318f);
        wall(.718f,.318f,.718f,-.006f);
        wall(.718f,-.006f,.55f,-.006f);
    }
    // Fourteen spans around the clear arc; the last two ends flare into
    // the two rectangular socket pockets. Leave the original low stop intact.
    const V centre=pt(0,0);
    V outside=pt(-.55f,-.006f),inside=pt(-.414f,.087f);
    for(int k=2;k<=15;++k){
        const float angle=PI*static_cast<float>(k)/16.f;
        const float u=-std::cos(angle),v=-std::sin(angle);
        const V nextOut=k==15?pt(.55f,-.006f):pt(.55f*u,.156f+.55f*v);
        const V nextIn=k==15?pt(.414f,.087f):pt(.42f*u,.156f+.42f*v);
        const float left=k==2?-.55f:-.55f*std::cos(PI*static_cast<float>(k-1)/16.f);
        const float right=k==15?.55f:.55f*u;
        mesh.quad(pt(left,-.42f),outside,nextOut,pt(right,-.42f),iron);
        mesh.tri(centre,nextIn,inside,facing);
        cheek(nextOut,outside);
        cheek(inside,nextIn);
        outside=nextOut;
        inside=nextIn;
    }
    const V first=pt(-.414f,.087f);
    mesh.tri(centre,first,inside,facing);
    cheek(inside,first);
}
inline Mesh makeDawn(){
    Mesh m;
    constexpr int nx=76,nz=92;
    constexpr float startX=-62,startZ=-47,step=1.65f;
    std::vector<Vertex> grid(size_t(nx+1)*(nz+1));
    for(int j=0;j<=nz;j++)for(int i=0;i<=nx;i++){
        const float x=startX+i*step,z=startZ+j*step,y=dawnTerrain(x,z);
        V n=unit({dawnTerrain(x-.5f,z)-dawnTerrain(x+.5f,z),1.f,dawnTerrain(x,z-.5f)-dawnTerrain(x,z+.5f)});
        float variation=.5f+.5f*noise(x*2.6f,z*2.8f);
        V rock=mix(rgb(76,91,121),rgb(138,141,159),variation);
        rock=mix(rock,rgb(156,147,174),smooth((y-2.5f)*.14f));
        const float bank=smooth((y-WATER)*.68f);
        rock=mix(rgb(104,99,140),rock,bank);
        const float road=-4.f+5.f*std::sin(z*.039f);
        rock=mix(rock,rgb(147,159,174),(1-smooth((std::abs(x-road)-.55f)/2.55f))*.61f);
        grid[j*(nx+1)+i]={{x,y,z},n,rock,11,0};
    }
    for(int j=0;j<nz;j++)for(int i=0;i<nx;i++){
        const int a=j*(nx+1)+i,b=a+1,d=a+nx+1,e=d+1;
        m.vertices.insert(m.vertices.end(),{grid[a],grid[d],grid[e],grid[a],grid[e],grid[b]});
    }
    // Keep both low banks on the real ground triangles. A wet clay apron,
    // broken shell crest and a drier slate shoulder replace the hard paint edge.
    {
        const auto tintBank123=[&](const Vertex& a,const Vertex& b,const Vertex& c,int key){
            const float mx=(a.pos.x+b.pos.x+c.pos.x)/3.f,mz=(a.pos.z+b.pos.z+c.pos.z)/3.f;
            if(mx<-54.f||mx>53.f||mz<-32.f||mz>54.f)return;
            const float area=smooth((mx+54.f)/6.f)*smooth((53.f-mx)/7.f)*
                smooth((mz+32.f)/6.f)*smooth((54.f-mz)/7.f);
            if(area<.01f)return;
            const auto contour=[](V p){
                return p.y-WATER+.075f*std::sin(.83f*p.x+.61f*p.z)+
                    .037f*std::sin(2.18f*p.x-.73f*p.z);
            };
            const float va=contour(a.pos),vb=contour(b.pos),vc=contour(c.pos);
            const float lo=std::min(va,std::min(vb,vc)),hi=std::max(va,std::max(vb,vc));
            struct Point{Vertex v;float d;};
            const auto layer=[&](float bottom,float top,V tint,float strength){
                if(lo>=top||hi<=bottom)return;
                std::array<Point,8> ring={Point{a,va},Point{b,vb},Point{c,vc}},next{};
                int n=3;
                for(int pass=0;pass<2;++pass){
                    const float edge=pass?top:bottom;
                    int count=0;
                    for(int k=0;k<n;++k){
                        const Point& l=ring[k];const Point& r=ring[(k+1)%n];
                        const bool in=pass?l.d<=edge:l.d>=edge,out=pass?r.d<=edge:r.d>=edge;
                        if(in)next[count++]=l;
                        if(in!=out&&l.d!=edge&&r.d!=edge){
                            const float t=(edge-l.d)/(r.d-l.d);
                            next[count++]={{mix(l.v.pos,r.v.pos,t),unit(mix(l.v.normal,r.v.normal,t)),
                                mix(l.v.color,r.v.color,t),11.f,0.f},edge};
                        }
                    }
                    if(count<3)return;
                    ring=next;n=count;
                }
                for(int k=0;k<n;++k){
                    const V p=ring[k].v.pos;
                    const float shell=.66f+.30f*smooth(.45f+.49f*noise(p.x*2.28f,p.z*3.21f));
                    // Salt crust breaks into scattered patches where the bank is steep.
                    const float relief=.71f+.29f*sat(ring[k].v.normal.y);
                    ring[k].v.color=mix(ring[k].v.color,tint,area*strength*shell*relief);
                    ring[k].v.pos.y+=.010f;
                }
                for(int k=2;k<n;++k)m.vertices.insert(m.vertices.end(),{ring[0].v,ring[k-1].v,ring[k].v});
            };
            layer(-.12f,.25f,rgb(52,95,101),.93f);
            layer(.25f,.45f,rgb(138,154,138),.87f);
            layer(.45f,.87f,mz<13.f?rgb(105,128,131):rgb(135,126,105),.68f);
            // Fractured shell/slate impressions, flush to one real triangle;
            // these are not rocks with a second collision surface.
            const bool approach=mx<-6.9f&&mx>-24.3f&&mz>-31.4f&&mz<-24.25f&&
                                mz<(-.57f*mx-31.70f)-1.7f;
            const bool scarceSilt=hi>.28f&&lo<1.0f&&mz>-11.5f&&mz<52.f;
            if((!approach&&!scarceSilt)||key%7>1)return;
            const float v=rand01(static_cast<uint32_t>(key)*2269u+801u);
            const auto at=[&](float u,float w,float lift){return a.pos*(1.f-u-w)+b.pos*u+c.pos*w+V{0,lift,0};};
            const float a0=.14f+.12f*v,c0=.14f+.091f*(1.f-v);
            const float len=.25f+.144f*v;
            const V face=mix(rgb(68,100,110),rgb(140,151,138),v);
            m.quad(at(a0,c0,.018f),at(a0+len,c0+.031f,.018f),
                   at(a0+len*.76f,c0+.132f,.018f),at(a0+.058f,c0+.105f,.018f),face,11.f);
            m.tri(at(a0+.022f,c0+.027f,.021f),at(a0+len*.86f,c0+.051f,.021f),
                  at(a0+.084f,c0+.081f,.021f),rgb(166,164,141),11.f);
        };
        for(int j=0;j<nz;++j)for(int i=0;i<nx;++i){
            const int a=j*(nx+1)+i,b=a+1,d=a+nx+1,e=d+1;
            tintBank123(grid[a],grid[d],grid[e],a*2);
            tintBank123(grid[a],grid[e],grid[b],a*2+1);
        }
    }
    // The dock keeps its original water quad material and ferry datum.
    // In the two inland channels reuse the depth-graded shore shader in
    // the wet cells only. The old checker-like gleam is not laid over it.
    {
        constexpr int row0=20,row1=63;
        constexpr float z0=startZ+step*row0,z1=startZ+step*row1;
        const V open=rgb(40,58,99);
        m.quad({-63,WATER,-48},{-63,WATER,z0},{65,WATER,z0},{65,WATER,-48},open,12.f);
        m.quad({-63,WATER,z1},{-63,WATER,108},{65,WATER,108},{65,WATER,z1},open,12.f);
        const V glaze=rgb(61,114,128),up{0,1,0};
        auto wet=[&](const Vertex& ground){
            return Vertex{{ground.pos.x,WATER,ground.pos.z},up,glaze,16.f,0.f,
                std::clamp(WATER-ground.pos.y,-.25f,3.15f),0.f};
        };
        const auto deep=[&](float x,float z){return Vertex{{x,WATER,z},up,glaze,16.f,0.f,2.9f,0.f};};
        for(int j=row0;j<row1;++j){
            for(int i=0;i<nx;++i){
                const int a=j*(nx+1)+i,b=a+1,d=a+nx+1,e=d+1;
                if(std::min(std::min(grid[a].pos.y,grid[b].pos.y),
                            std::min(grid[d].pos.y,grid[e].pos.y))>WATER+.017f)continue;
                const Vertex u=wet(grid[a]),v=wet(grid[b]),w=wet(grid[d]),x=wet(grid[e]);
                m.vertices.insert(m.vertices.end(),{u,w,x,u,x,v});
            }
            const int l=j*(nx+1),r=l+nx,l1=l+nx+1,r1=r+nx+1;
            const Vertex a=wet(grid[l]),b=wet(grid[l1]),c=wet(grid[r]),d=wet(grid[r1]);
            const auto l0=deep(-63.f,a.pos.z),l2=deep(-63.f,b.pos.z);
            const auto r0=deep(65.f,c.pos.z),r2=deep(65.f,d.pos.z);
            m.vertices.insert(m.vertices.end(),{l0,l2,b,l0,b,a,c,d,r2,c,r2,r0});
        }
    }
    const auto footpath=[&](std::initializer_list<V> points,float width,V hue){
        const std::vector<V> path(points);
        std::vector<V> offset;
        offset.reserve(path.size());
        auto normal=[](V from,V to){const V dir=unit(to-from);return V{dir.z,0,-dir.x};};
        for(size_t i=0;i<path.size();i++){
            const V incoming=i?normal(path[i-1],path[i]):normal(path[i],path[i+1]);
            const V outgoing=i+1<path.size()?normal(path[i],path[i+1]):incoming;
            const V join=unit(incoming+outgoing);
            offset.push_back(join*(width*.5f/std::max(.62f,dot(join,outgoing))));
        }
        for(size_t segment=0;segment+1<path.size();segment++){
            const V change=path[segment+1]-path[segment];
            const int divisions=std::max(1,int(std::ceil(length(change)/1.45f)));
            auto stamp=[&](float fraction,float side){
                V at=path[segment]+change*fraction+mix(offset[segment],offset[segment+1],fraction)*side;
                at.y=floorAt(3,at.x,at.z)+.17f;
                return at;
            };
            for(int i=0;i<divisions;i++){
                const float a=float(i)/divisions,b=float(i+1)/divisions;
                m.quad(stamp(a,-1),stamp(b,-1),stamp(b,1),stamp(a,1),hue,13);
            }
        }
    };
    footpath({{0,0,-29},{-7,0,-24},{-15,0,-20},{-18,0,-17},{-9,0,-12},{-4,0,-6},{-4,0,8},{-10,0,13}},2.8f,rgb(129,137,160));
    footpath({{-10,0,13},{-20,0,15},{-27,0,18},{-22,0,25},{-16,0,32},{-10,0,40},{-6,0,51},{-3,0,59},{0,0,69},{0,0,86}},2.8f,rgb(119,133,160));
    footpath({{-4,0,8},{3,0,9},{14,0,10},{26,0,17},{29,0,27},{29,0,39},{18,0,46},{-4,0,49}},2.4f,rgb(129,129,162));
    appendDawnPumps(m);
    appendDawnHomeLights(m);
    appendDawnSettledBank120(m);
    Mesh dawnWalkBridge;
    appendDawnSaddles96(m,&dawnWalkBridge);
    m.vertices.insert(m.vertices.end(),dawnWalkBridge.vertices.begin(),dawnWalkBridge.vertices.end());
    appendDawnTread95(m);
    appendDawnMooring94(m);
    return m;
}
inline void shipDeckSlab(Mesh& mesh, V a, V b, V c, V d, float thickness, V top, V edge){
    const V down{0,-thickness,0};
    mesh.quad(a,b,c,d,top);
    mesh.quad(a+down,d+down,c+down,b+down,edge);
    mesh.quad(b,a,a+down,b+down,edge);
    mesh.quad(c,b,b+down,c+down,edge);
    mesh.quad(d,c,c+down,d+down,edge);
    mesh.quad(a,d,d+down,a+down,edge);
}
inline void shipDeckRail(Mesh& mesh,V a,V b,V paint){
    const V offset=unit(V{a.z-b.z,0,b.x-a.x})*.045f;
    shipDeckSlab(mesh,a-offset,b-offset,b+offset,a+offset,.08f,paint,paint*.65f);
}
// Use the same diagonal as the dawn terrain tiles. Feet are buried into the
// rendered slope, while the rescue simulation keeps its analytical floor.
inline float wardGround(float x,float z){
    constexpr float pitch=1.65f;
    const float x0=-62.f+pitch*std::floor((x+62.f)/pitch);
    const float z0=-47.f+pitch*std::floor((z+47.f)/pitch);
    const float u=(x-x0)/pitch,v=(z-z0)/pitch;
    return dawnTerrain(x0,z0)*(1.f-std::max(u,v))+dawnTerrain(x0+pitch,z0+pitch)*std::min(u,v)+
        (u<v?dawnTerrain(x0,z0+pitch)*(v-u):dawnTerrain(x0+pitch,z0)*(u-v));
}
// Rain hoods beyond the seawall. The three cold lenses repeat the
// stamped brass approach: three cuts, two cuts, then one at the pier.
// No solid is placed on the walkable bank (southern limit z=-40).
inline void appendDawnSettledBank120(Mesh& m){
    const V grout=rgb(66,86,98),blue=rgb(112,163,175),pearl=rgb(167,186,179),
            rust=rgb(143,112,96),timber=rgb(106,106,110),slate=rgb(57,79,103),
            gray=rgb(86,101,119),chalk=rgb(127,141,147),glass=rgb(115,171,182);
    auto wing=[&](V a,V b,float side,float start,float end,V hue){
        const V d=unit(b-a),n{d.z,0,-d.x};
        auto pt=[&](float t,float edge){V v=mix(a,b,t)+n*(side*edge);
            v.y=wardGround(v.x,v.z)+.187f;return v;};
        auto tile=[&](float t,float u,float l,float r,V c){
            const V a0=pt(t,l),b0=pt(u,l),b1=pt(u,r),a1=pt(t,r);
            if(side>0)m.quad(a0,b0,b1,a1,c,13.f);else m.quad(a1,b1,b0,a0,c,13.f);
        };
        for(int i=0;i<6;++i){const float t=mix(start,end,i/6.f),u=mix(start,end,(i+.82f)/6.f);
            tile(t,u,.93f,1.22f,grout);tile(t+.003f,u-.003f,.958f,1.05f,hue);
            tile(t+.012f,u-.004f,1.058f,1.192f,i%3==0?pearl:hue);
        }
    };
    wing({-7,0,-24},{-15,0,-20},-1,.10f,.91f,blue);
    wing({-15,0,-20},{-18,0,-17},-1,.12f,.81f,blue);
    wing({-23,0,22},{-32,0,34},1,.05f,.79f,rust);
    const auto house=[&](float east,float z,float span,float high,bool ward){
        const float west=std::max(-61.9f,east-4.70f),a=z-span,b=z+span;
        const float y=wardGround(east,z)-.24f,h=y+high,r=h+1.06f;
        shipDeckSlab(m,{west,h,a},{west,h,b},{east,h,b},{east,h,a},high,gray,slate);
        const float ridge=(east+west)*.5f;
        m.quad({ridge,r,a-.22f},{ridge,r,b+.22f},{east+.21f,h,b+.22f},{east+.21f,h,a-.22f},ward?gray:timber);
        m.quad({west-.18f,h,a-.22f},{west-.18f,h,b+.22f},{ridge,r,b+.22f},{ridge,r,a-.22f},slate);
        m.tri({west,h,a},{east,h,a},{ridge,r,a},gray);
        m.tri({east,h,b},{west,h,b},{ridge,r,b},slate);
        const float xx=east+.013f;
        const int n=ward?3:2;
        for(int i=0;i<n;++i){const float zz=mix(a,b,(i+1.f)/(n+1.f));
            auto pane=[&](float l,float u,float low,float hi,V c,float d){
                m.quad({xx+d,low,u},{xx+d,low,l},{xx+d,hi,l},{xx+d,hi,u},c,18.f);};
            pane(zz-.47f,zz+.47f,y+high*.46f,y+high*.75f,grout,0.f);
            pane(zz-.40f,zz+.40f,y+high*.5f,y+high*.70f,ward?glass:chalk,.022f);
        }
    };
    house(-56.5f,-20.7f,2.86f,3.16f,true);
    house(-58.3f,-12.4f,3.02f,4.06f,true);
    house(-56.1f,-4.5f,2.40f,2.61f,true);
    house(-56.9f,37.0f,2.28f,2.49f,false);
    house(-58.5f,44.0f,2.52f,3.22f,false);
}
inline void appendDawnHomeLights(Mesh& m){
    const auto& dock=returnBoatStops()[0];
    const V shale=rgb(54,66,88),edge=rgb(98,119,135),
            iron=rgb(47,63,86),hood=rgb(166,116,76),oxide=rgb(73,109,117),
            amber=rgb(230,171,111),milk=rgb(243,206,160),marker=rgb(118,155,158);
    struct Post {float dx,dz,height;};
    constexpr Post posts[]={{.14f,-14.92f,1.61f},{4.14f,-16.43f,1.92f},
                            {8.47f,-18.27f,2.31f}};
    for(int i=0;i<3;++i){
        const Post& p=posts[i]; const float x=dock.x+p.dx,z=dock.z+p.dz;
        const V f=unit(V{dock.x-x,0.f,dock.z-z});
        const V u{f.z,0.f,-f.x}, base{x,wardGround(x,z),z};
        const auto at=[&](float a,float b,float y){return base+u*a+f*b+V{0.f,y,0.f};};
        const auto ring=[&](float a,float b,float y){
            return std::array<V,4>{at(-a,-b,y),at(-a,b,y),at(a,b,y),at(a,-b,y)};
        };
        const auto transition=[&](const std::array<V,4>& a,const std::array<V,4>& b,V c){
            for(size_t j=0;j<4;++j){const size_t k=(j+1)%4;m.quad(a[j],a[k],b[k],b[j],c);}
        };
        const auto block=[&](float a,float b,float lo,float hi,V side,V top){
            const auto low=ring(a,b,lo),high=ring(a,b,hi);
            transition(low,high,side);m.quad(high[0],high[1],high[2],high[3],top);
        };
        const float h=p.height;
        block(.29f,.23f,-.38f,.118f,shale,edge);
        transition(ring(.155f,.138f,.108f),ring(.098f,.087f,h-.20f),iron);
        block(.161f,.145f,.172f,.223f,hood,edge);
        block(.213f,.159f,h-.385f,h-.035f,iron,edge);
        transition(ring(.265f,.201f,h-.059f),ring(.146f,.116f,h+.062f),hood);
        const auto cap=ring(.146f,.116f,h+.062f);
        m.quad(cap[0],cap[1],cap[2],cap[3],hood);
        m.quad(at(-.177f,.162f,h-.353f),at(.177f,.162f,h-.353f),
               at(.177f,.162f,h-.086f),at(-.177f,.162f,h-.086f),hood);
        m.quad(at(-.153f,.166f,h-.327f),at(.153f,.166f,h-.327f),
               at(.153f,.166f,h-.110f),at(-.153f,.166f,h-.110f),milk,float(124+i));
        m.quad(at(-.153f,.169f,h-.327f),at(.153f,.169f,h-.327f),
               at(.153f,.169f,h-.295f),at(-.153f,.169f,h-.295f),amber,float(124+i));
        for(int mark=0;mark<=i;++mark){
            const float a=(mark-.5f*i)*.060f;
            m.quad(at(a-.016f,.143f,h-.63f),at(a+.016f,.143f,h-.63f),
                   at(a+.016f,.143f,h-.47f),at(a-.016f,.143f,h-.47f),marker);
        }
        // Folded retaining strap under the coloured enamel.
        block(.142f,.142f,h-.66f,h-.438f,oxide,edge);
    }
    // Flush route studs fan off the old western footpath towards the dock.
    // Use the visible triangulation; never flatten the old walking surface.
    const V route=unit(V{1.f,0.f,-.47f});
    const V crossRoute{route.z,0.f,-route.x};
    for(int i=0;i<3;++i){
        const V c=V{dock.x,0.f,dock.z}-route*(2.72f+float(i)*2.95f);
        const auto spot=[&](float a,float b,float layer){
            V v=c+route*a+crossRoute*b;
            v.y=wardGround(v.x,v.z)+layer;
            return v;
        };
        for(int slot=0;slot<=i;++slot){
            const float a=(.5f*i-slot)*.232f;
            // Inlaid chevrons, not another floating task icon.
            for(int side:{-1,1}){
                const float sign=float(side);
                const auto vane=[&](float half,float reach,float layer,V ink,float material){
                    V a0=spot(a+.075f-half,0.f,layer),a1=spot(a+.075f+half,0.f,layer);
                    V b0=spot(a-.071f-half,sign*reach,layer),b1=spot(a-.071f+half,sign*reach,layer);
                    if(side>0)m.quad(a0,a1,b1,b0,ink,material);
                    else m.quad(a1,a0,b0,b1,ink,material);
                };
                vane(.079f,.296f,.017f,iron,0.f);
                vane(.055f,.274f,.025f,hood,0.f);
                vane(.030f,.238f,.033f,marker,float(127+i));
            }
        }
    }
}
// A folded bronze mooring ring on the east apron of the dawn return pier.
// The painted station and the walk-up lane through its centre stay untouched.
// The bronze itself is the middle of the step. The shoulder webs and
// the ring use the very same three upper points of the octagonal stock.
// Keep the pivot and low stop at their original heights; there is no
// separate graphic floating above a cover.
inline V dawnBowSeat99(int section99,int face99){
    const float angle99=PI*static_cast<float>(section99)/16.f;
    const float radial99=.485f+.047f*std::cos(PI*.25f*static_cast<float>(face99));
    const float u99=-radial99*std::cos(angle99),v99=.156f-radial99*std::sin(angle99);
    const V centre99=DawnTread95::origin();
    const float x99=centre99.x+.8f*u99-.6f*v99,z99=centre99.z+.6f*u99+.8f*v99;
    const float top99=DawnTread95::crown(x99,z99);
    // Flush at both ends. Between the ends, leave an actual raised wear
    // line about 4 mm below the crown. No point rises above a pivot ear.
    const bool crown99=face99==2&&section99>2&&section99<14;
    const float y99=crown99?std::min(top99-.004f,wardGround(x99,z99)+.1675f):top99-.00825f;
    return {x99,y99,z99};
}
inline void appendDawnMooring94(Mesh& mesh){
    const Stop& dock=returnBoatStops()[0];
    const V steel=rgb(58,76,98),bed=rgb(40,55,80),trim=rgb(103,154,161);
    const V copper=rgb(202,133,80),wear=rgb(238,190,124),patina=rgb(93,120,127);
    // Survey along the berth, not the screen. Seat all profiles on the same
    // triangle interpolation as the visible terrain, including the buried skirt.
    const auto point=[&](float u,float v,float rise){
        const float x=dock.x+2.085f+.8f*u-.6f*v;
        const float z=dock.z+.43f+.6f*u+.8f*v;
        return V{x,wardGround(x,z)+rise,z};
    };
    using Loop94=std::array<V,8>;
    const auto plate=[&](float width,float depth,float cut,float rise){
        const auto p=[&](float u,float v){return point(u,v,rise);};
        return Loop94{p(cut-width,-depth),p(width-cut,-depth),p(width,cut-depth),p(width,depth-cut),
                      p(width-cut,depth),p(cut-width,depth),p(-width,depth-cut),p(-width,cut-depth)};
    };
    const auto base=plate(.925f,.598f,.158f,-.105f);
    const auto edge=plate(.925f,.598f,.158f,.024f);
    const auto rim=plate(.877f,.550f,.131f,.066f);
    const auto throat=plate(.793f,.466f,.108f,.066f);
    const auto well=plate(.758f,.431f,.088f,.032f);
    const V floorPin=point(0,0,.032f),buried=point(0,0,-.105f);
    for(size_t i=0;i<8;++i){
        const size_t j=(i+1u)%8u;
        const auto wall=[&](const Loop94& outer,const Loop94& inner,V tint){
            mesh.quad(outer[i],inner[i],inner[j],outer[j],tint);
        };
        wall(base,edge,steel);
        wall(edge,rim,trim);
        wall(rim,throat,i%2u?copper:patina);
        wall(throat,well,steel);
        mesh.tri(floorPin,well[j],well[i],bed);
        mesh.tri(buried,base[i],base[j],steel);
    }
    // Two sockets carry the pivot. A low stop takes the folded bow's weight.
    constexpr float hinge=.156f,radius=.485f,axis=.110f;
    const auto support=[&](float u,float v,float halfU,float halfV,float top,V paint){
        shipDeckSlab(mesh,point(u-halfU,v-halfV,top),point(u-halfU,v+halfV,top),
            point(u+halfU,v+halfV,top),point(u+halfU,v-halfV,top),top-.012f,paint,steel);
    };
    for(float side:{-1.f,1.f})support(side*.617f,hinge,.085f,.147f,.168f,trim);
    support(0,hinge-radius,.155f,.074f,.073f,patina);
    const auto section=[&](float u,float v,float du,float dv,float gauge){
        Loop94 loop{};
        for(size_t k=0;k<loop.size();++k){
            const float a=PI*.25f*static_cast<float>(k);
            const float out=gauge*std::cos(a);
            loop[k]=point(u+du*out,v+dv*out,axis+gauge*std::sin(a));
        }
        return loop;
    };
    const auto link=[&](const Loop94& a,const Loop94& b,V paint,V highlight){
        for(size_t k=0;k<a.size();++k){
            const size_t n=(k+1u)%a.size();
            mesh.quad(a[k],a[n],b[n],b[k],k==1u||k==2u?highlight:k>=4u?paint*.68f:paint);
        }
    };
    // Both ends of the pin terminate inside the sockets. Both ends of the
    // smaller semicircular bow terminate inside the pin.
    link(section(-.617f,hinge,0,-1,.053f),section(.617f,hinge,0,-1,.053f),steel,patina);
    auto last=section(-radius,hinge,-1,0,.047f);
    for(int i=1;i<=16;++i){
        const float a=PI*static_cast<float>(i)/16.f;
        const float du=-std::cos(a),dv=-std::sin(a);
        auto next=section(radius*du,hinge+radius*dv,du,dv,.047f);
        if(i>=2&&i<=14)for(int face99:{1,2,3})next[face99]=dawnBowSeat99(i,face99);
        link(last,next,copper,wear);
        last=next;
    }
}
// Twin removable ledges. The straight pin retains its straps; the bow
// is flanked by two narrow bearing webs and staggered bronze fasteners.
inline void appendDawnSaddles96(Mesh& mesh,Mesh* walkBridge){
    const V iron=rgb(57,80,96),edge=rgb(103,140,145),bronze=rgb(183,127,84);
    const V brushed=rgb(217,158,98),shade=rgb(93,80,74);
    const auto point=[](float u,float v,float recess){
        const V c=DawnTread95::origin();
        const float x=c.x+.8f*u-.6f*v,z=c.z+.6f*u+.8f*v;
        return V{x,DawnTread95::crown(x,z)-recess,z};
    };
    // The four points run across the slot, from one original wall to
    // the other. Sloping backs avoid a coincident face on either wall.
    struct Cross96{V a,b,c,d;};
    const auto ledges=[&](const Cross96& from,const Cross96& to,bool first,bool last){
        const auto rail=[&](V p,V q,V r,V s,bool outer){
            const V drop{0,.015f,0};
            const V startKey=unit(q-p)*.012f,endKey=unit(s-r)*.012f;
            const V pp=p-drop-(outer?V{}:startKey),qq=q-drop+(outer?startKey:V{});
            const V rr=r-drop-(outer?V{}:endKey),ss=s-drop+(outer?endKey:V{});
            mesh.quad(p,r,s,q,outer?edge:iron);
            mesh.quad(pp,qq,ss,rr,iron);
            mesh.quad(r,p,pp,rr,iron);
            mesh.quad(q,s,ss,qq,iron);
            if(first)mesh.quad(p,q,qq,pp,iron);
            if(last)mesh.quad(s,r,rr,ss,iron);
        };
        rail(from.a,from.b,to.a,to.b,false);
        rail(from.c,from.d,to.c,to.d,true);
    };
    // Only the two flared ends and straight pivot use a continuous web.
    // Across the twelve middle chords the wear surface is the stock itself.
    const auto bridgeTop98=[&](const Cross96& a,const Cross96& b){
        // Slightly below the original alternating copper straps, while
        // touching the same lip side walls. Do not cover the cast braces.
        const V sink98{0,.00175f,0};
        if(walkBridge)walkBridge->quad(a.b-sink98,b.b-sink98,b.c-sink98,a.c-sink98,iron);
    };
    const auto strap=[&](const Cross96& a,const Cross96& b,V finish){
        const V sink{0,.001f,0};
        shipDeckSlab(mesh,mix(a.b,a.a,.28f)-sink,mix(b.b,b.a,.28f)-sink,
            mix(b.c,b.d,.28f)-sink,mix(a.c,a.d,.28f)-sink,.003f,finish,shade);
    };
    // Follow the same fourteen chord pairs as the D-shaped recess.
    // Keep both socket flares open. Work on the chords so that the ledge
    // roots and the walls share their entire edge, including the end bays.
    const auto arc=[&](int k){
        constexpr float recess=.0065f;
        const float angle=PI*static_cast<float>(k)/16.f;
        const float u=-std::cos(angle),v=-std::sin(angle);
        const bool end=k==1||k==15;
        const float sign=k==1?-1.f:1.f;
        const V a=end?point(sign*.414f,.087f,recess):point(.42f*u,.156f+.42f*v,recess);
        const V d=end?point(sign*.55f,-.006f,recess):point(.55f*u,.156f+.55f*v,recess);
        return Cross96{a,mix(a,d,5.f/26.f),mix(d,a,5.f/26.f),d};
    };
    for(int k=1;k<15;++k){
        const auto a=arc(k),b=arc(k+1);
        ledges(a,b,k==1,k==14);
        if(k==1||k==14){bridgeTop98(a,b);continue;}
        if(walkBridge){
            const V down99{0,.00175f,0};
            walkBridge->quad(a.b-down99,b.b-down99,dawnBowSeat99(k+1,3),dawnBowSeat99(k,3),iron);
            walkBridge->quad(dawnBowSeat99(k,1),dawnBowSeat99(k+1,1),b.c-down99,a.c-down99,iron);
        }
        const auto section=[&](float t){
            return Cross96{mix(a.a,b.a,t),mix(a.b,b.b,t),mix(a.c,b.c,t),mix(a.d,b.d,t)};
        };
        // Seat each transverse fastener in one lip instead of passing a
        // solid bronze strap through the working ridge. Keep the pin intact.
        const auto rivet99=[&](const Cross96& q99,float f99){
            const V lift99{0,.0015f,0};
            return (k%2?mix(q99.a,q99.b,f99):mix(q99.c,q99.d,f99))+lift99;
        };
        const auto l99=section(.37f),r99=section(.63f);
        shipDeckSlab(mesh,rivet99(l99,.16f),rivet99(r99,.16f),rivet99(r99,.84f),
            rivet99(l99,.84f),.003f,k%3==0?brushed:bronze,shade);
    }
    // The straight pivot stands slightly higher. Seat the retaining
    // straps closer to the surface and keep the sockets accessible.
    const auto pin=[&](float u){
        constexpr float recess=.0015f;
        return Cross96{point(u,.087f,recess),point(u,.116f,recess),
            point(u,.196f,recess),point(u,.225f,recess)};
    };
    ledges(pin(.406f),pin(-.406f),true,true);
    bridgeTop98(pin(.406f),pin(-.406f));
    // Wrap the socket flares without touching the raised pivot blocks.
    // Six shoulder panels and a splayed tip on each side, all on the
    // actual slot boundary. Leave the ear itself visible and uncovered.
    if(walkBridge)for(float side98:{-1.f,1.f}){
        const auto cap98=[&](float u,float v){return point(side98*u,v,.0015f);};
        const auto shoulder98=[&](V a,V b,V c,V d,V paint){
            if(side98>0.f)walkBridge->quad(d,c,b,a,paint);
            else walkBridge->quad(a,b,c,d,paint);
        };
        const V a98=cap98(.406f,.087f),b98=cap98(.414f,.087f);
        const V c98=cap98(.55f,-.006f),d98=cap98(.718f,-.006f);
        const V e98=cap98(.718f,.318f),f98=cap98(.518f,.318f);
        const V g98=cap98(.518f,.225f),h98=cap98(.406f,.225f);
        const V p98=cap98(.532f,.009f),q98=cap98(.702f,.009f);
        const V r98=cap98(.702f,.303f),s98=cap98(.532f,.303f);
        const V j98=cap98(.532f,.225f);
        shoulder98(c98,d98,q98,p98,edge);
        shoulder98(d98,e98,r98,q98,bronze);
        shoulder98(e98,f98,s98,r98,edge);
        shoulder98(f98,g98,j98,s98,bronze);
        shoulder98(g98,h98,a98,b98,iron);
        shoulder98(b98,p98,j98,g98,edge);
        if(side98>0.f)walkBridge->tri(p98,c98,b98,iron);
        else walkBridge->tri(b98,c98,p98,iron);
    }
    for(int i=-5;i<=5;++i){
        const float u=.078f*static_cast<float>(i);
        strap(pin(u+.012f),pin(u-.012f),i==0?brushed:bronze);
    }
}
// 95: two emergency rooms, 96: normal ward, 97: evacuation feed,
// 98: painted structure, 99: protected transport lights, 100: first floor.
struct WardJoinery {
    Mesh& mesh;
    const V steel=rgb(58,76,98),shell=rgb(205,220,209),copper=rgb(202,133,80);
    const V glass=rgb(62,137,178),trim=rgb(103,154,161);
    void beam(V a,V b,float halfWidth,float halfDepth,V paint,float material=98.f)const{
        const V axis=unit(b-a);
        const V width=std::abs(axis.y)>.999f?V{1,0,0}:unit(cross({0,1,0},axis));
        const V w=width*halfWidth,d=cross(axis,width)*halfDepth;
        const V corners[]={V{}-w-d,w-d,w+d,d-w};
        for(int j=0;j<4;++j){
            const V p=corners[j],q=corners[(j+1)%4];
            mesh.quad(a+p,a+q,b+q,b+p,paint,material);
        }
        mesh.quad(a+corners[3],a+corners[2],a+corners[1],a+corners[0],paint,material);
        mesh.quad(b+corners[0],b+corners[1],b+corners[2],b+corners[3],paint,material);
    }
    void block(V mid,float x,float y,float z,V paint,float material=98.f)const{
        const V h{0,y,0};
        beam(mid-h,mid+h,x,z,paint,material);
    }
    void pile(V cap,float gauge)const{
        const float soil=wardGround(cap.x,cap.z);
        const V base{cap.x,soil,cap.z};
        block(base,gauge+.12f,.35f,gauge+.12f,steel);
        block(base+V{0,.37f,0},gauge+.075f,.065f,gauge+.075f,copper);
        beam(base+V{0,.42f,0},cap,gauge,gauge,shell);
        block(cap-V{0,.32f,0},gauge+.035f,.14f,gauge+.035f,trim);
        beam(base+V{gauge,.42f,0},cap+V{gauge,0,0},.035f,.06f,steel);
    }
};
// The piers stand in the sea outside the playable rim. Only the inlaid
// tracks touch the route between a puzzle, its desk and the control ring.
inline void appendArchiveMasts(Mesh& m,float left,float front,float pitch){
    const V iron=rgb(61,60,91),ink=rgb(44,47,78),pearl=rgb(196,196,209),brass=rgb(203,150,101);
    const WardJoinery frame{m};
    auto bed=[&](V at,float rise){
        // Same diagonal and heights as makeArchive, including the north rise.
        const float x=left+pitch*std::floor((at.x-left)/pitch);
        const float z=front+pitch*std::floor((at.z-front)/pitch);
        const float u=(at.x-x)/pitch,v=(at.z-z)/pitch;
        at.y=archiveTerrain(x,z)*(1-std::max(u,v))+archiveTerrain(x+pitch,z+pitch)*std::min(u,v)+
            (u<v?archiveTerrain(x,z+pitch)*(v-u):archiveTerrain(x+pitch,z)*(u-v))+rise;
        return at;
    };
    // a,b are on the start edge, c,d on the end edge.
    auto glass=[&](V a,V b,V c,V d,V hue,float mat,float u,float endU,float channel){
        m.quad(a,b,c,d,hue,mat);
        constexpr bool endVertex[]={false,false,true,false,true,true};
        for(size_t i=0;i<6;++i){
            auto& vertex=m.vertices[m.vertices.size()-6+i];
            vertex.u=endVertex[i]?endU:u;vertex.v=channel;
        }
    };
    auto direction=[](float turn){return V{std::sin(2*PI*turn),0,std::cos(2*PI*turn)};};
    auto bezel=[&](V at,float radius,int branch,float mat,int channel){
        const bool clock=mat==112;
        const int steps=clock?100:36;
        for(int j=0;j<steps;++j){
            const float u=float(j)/steps,v=float(j+1)/steps;
            const V a=direction(u)*radius,b=direction(v)*radius;
            auto band=[&](float r0,float r1,float h0,float h1,V color){
                m.quad(bed(at+a*r0,h0),bed(at+a*r1,h1),bed(at+b*r1,h1),bed(at+b*r0,h0),color);
            };
            band(.94f,1.f,.082f,-.032f,iron);
            band(.85f,.94f,.082f,.082f,j%(clock?5:3)?ink:brass);
            // The 100 divisions put the actual open/close boundaries on seams.
            const float stripe=clock?float(u>=ArchiveDialOpen&&u<ArchiveDialClose):float(channel);
            glass(bed(at+a*.68f,.071f),bed(at+a*.85f,.082f),bed(at+b*.85f,.082f),bed(at+b*.68f,.071f),
                  ArchiveMastColors[branch],mat,u,v,stripe);
            band(.60f,.68f,-.025f,.071f,pearl);
            if(clock){
                glass(bed(at+a*.08f,.055f),bed(at+a*.64f,.056f),bed(at+b*.64f,.056f),bed(at+b*.08f,.055f),
                      ink,mat,u,v,2);
                m.tri(bed(at,.076f),bed(at+a*.08f,.055f),bed(at+b*.08f,.055f),brass);
            }
        }
    };
    auto normal=[](V a,V b){return unit({a.z-b.z,0,b.x-a.x});};
    auto line=[&](V a,V b,V first,V last,int branch,float mat,float lane,float startU,float endU){
        const int n=std::max(1,int(std::ceil(horizontal(a,b)/.63f)));
        const float half=mat==114?.105f:.14f;
        for(int j=0;j<n;++j){
            const float t=float(j)/n,next=float(j+1)/n;
            const V from=mix(a,b,t),to=mix(a,b,next);
            const V w=mix(first,last,t)*half,q=mix(first,last,next)*half;
            const V p0=bed(from-w,.052f),p1=bed(from+w,.052f),p2=bed(to+q,.052f),p3=bed(to-q,.052f);
            const V edge=j%6==0?brass:iron;
            m.quad(bed(from-w*1.76f,-.03f),p0,p3,bed(to-q*1.76f,-.03f),edge);
            m.quad(p1,bed(from+w*1.76f,-.03f),bed(to+q*1.76f,-.03f),p2,edge);
            glass(p0,p1,p2,p3,ArchiveMastColors[branch],mat,mix(startU,endU,t),mix(startU,endU,next),lane);
        }
    };
    auto link=[&](V a,float r0,V b,float r1,int branch,float mat,float lane){
        const V w=normal(a,b),axis{w.z,0,-w.x};
        line(a+axis*r0,b-axis*r1,w,w,branch,mat,lane,0,1);
    };
    const auto& posts=archiveEchoPosts();
    for(int j=0;j<2;++j)bezel(posts[j],1.18f,0,111,j);
    bezel(archiveClockPad(),1.55f,1,112,0);
    link(posts[0],1.13f,posts[1],1.13f,0,111,2);
    // Inlaid into the two real echo pads: match the paper's split sole
    // and diagonal sipes, not a new marker/collision or an extra pulse.
    const V traceForward129=unit(posts[1]-posts[0]-V{0,posts[1].y-posts[0].y,0});
    const V toDesk129=archiveConduits()[0].front()-posts[1];
    const V traceExit129=unit(V{toDesk129.x,0,toDesk129.z});
    for(int pad129=0;pad129<2;++pad129){
        const V at129=posts[pad129];
        const V fwd129=pad129?unit(traceForward129+traceExit129):traceForward129;
        const V across129{fwd129.z,0,-fwd129.x};
        auto foot129=[&](float x129,float row129,float lift129){
            return bed(at129+across129*(x129*.0305f)-fwd129*(row129*.0305f),lift129);
        };
        for(int sector129=0;sector129<36;++sector129){
            const V a129=direction(float(sector129)/36.f),b129=direction(float(sector129+1)/36.f);
            m.tri(bed(at129,.025f),bed(at129+a129*.695f,.025f),bed(at129+b129*.695f,.025f),rgb(47,69,89));
        }
        constexpr V fore129[]={{-7,0,3},{-9,0,-3},{-9.5f,0,-10},{-7.3f,0,-16},{-3,0,-19},{2,0,-19.8f},
            {6.5f,0,-18},{9.1f,0,-14},{9.8f,0,-9},{8.6f,0,-3},{7,0,3}};
        constexpr V heel129[]={{-6,0,7},{6,0,7},{5.45f,0,12},{4,0,15.7f},{.1f,0,17.65f},{-4,0,16},{-6,0,14}};
        auto sole129=[&](const auto& rim129,float center129){
            constexpr size_t count129=sizeof(rim129)/sizeof(rim129[0]);
            for(size_t k129=0;k129<count129;++k129){
                const V a129=rim129[k129],b129=rim129[(k129+1)%count129];
                const size_t first129=m.vertices.size();
                m.tri(foot129(0,center129,.049f),foot129(a129.x,a129.z,.049f),foot129(b129.x,b129.z,.049f),
                    ArchiveMastColors[0],111.f);
                for(size_t n129=first129;n129<m.vertices.size();++n129)m.vertices[n129].v=float(pad129);
            }
        };
        sole129(fore129,-8.f);
        sole129(heel129,11.f);
        for(float row129:{-5.f,0.f})
            m.quad(foot129(-5.6f,row129-.56f,.054f),foot129(5.7f,row129-3.54f,.054f),
                foot129(5.7f,row129-2.46f,.054f),foot129(-5.6f,row129+.56f,.054f),rgb(32,56,77));
        // One/two raised-looking but flush brass stitches label the original
        // positions visually even before the blue glass becomes active.
        for(int pin129=0;pin129<=pad129;++pin129){
            const float row129=pad129?(pin129?1.65f:-1.65f):0.f;
            m.quad(foot129(-16.4f,row129-1.02f,.046f),foot129(-12.25f,row129-1.02f,.046f),
                foot129(-12.25f,row129+1.02f,.046f),foot129(-16.4f,row129+1.02f,.046f),brass);
        }
    }
    for(int branch=0;branch<2;++branch){
        const auto& path=archiveConduits()[branch];
        const V desk=path.front(),hue=ArchiveMastColors[branch];
        const float side=branch?1.f:-1.f;
        bezel(desk,1.32f,branch,113,branch);
        link(branch?archiveClockPad():posts[1],branch?1.49f:1.13f,desk,1.27f,branch,branch?112.f:111.f,3);
        auto seam=[&](size_t k){
            if(!k)return normal(path[0],path[1]);
            if(k+1==path.size())return normal(path[k-1],path[k]);
            const V incoming=normal(path[k-1],path[k]),outgoing=normal(path[k],path[k+1]);
            const V joint=unit(incoming+outgoing);
            return joint*(1.f/std::max(.5f,dot(joint,outgoing)));
        };
        for(size_t j=0;j+1<path.size();++j){
            const float count=float(path.size()-1);
            line(path[j],path[j+1],seam(j),seam(j+1),branch,114,float(branch),float(j)/count,float(j+1)/count);
        }
        // Reuse only the beam geometry. All fittings use archive materials.
        auto beam=[&](V a,V b,float size,V color,float mat=115.f){
            const size_t first=m.vertices.size();
            frame.beam(a,b,size,size,color,mat);
            if(mat==113.f)for(size_t k=first;k<m.vertices.size();++k)m.vertices[k].v=float(branch);
        };
        const float span=archiveWidth(desk.z)+1.62f-std::abs(desk.x);
        auto point=[&](float u,float h,float offset){return desk+V{side*u,h,offset};};
        for(float s:{-1.f,1.f}){
            const float z=s*1.13f;
            const V foot=point(span,-desk.y-1.6f,z);
            beam(foot,point(span,11.2f,z),.26f,iron);
            beam(foot,point(span,1.1f,z),.43f,ink);
            for(float h:{.98f,3.8f,7.6f,10.9f})beam(point(span,h,z),point(span,h+.22f,z),.34f,brass);
            beam(point(span,4.2f,z),point(span*.66f,7.8f,z),.112f,pearl);
            beam(point(span,11.f,z),point(1.8f,8.74f,z),.047f,brass);
            beam(point(span,7.83f,z),point(-.97f,7.83f,z),.16f,iron);
            beam(point(span,8.67f,z),point(-.97f,8.67f,z),.095f,pearl);
            for(int k=0;k<9;++k){
                const float a=mix(-.97f,span,k/9.f),b=mix(-.97f,span,(k+1)/9.f);
                beam(point(a,k%2?8.67f:7.83f,z),point(b,k%2?7.83f:8.67f,z),.062f,brass);
            }
        }
        for(float u:{-.97f,.94f,span*.66f,span})beam(point(u,7.83f,-1.13f),point(u,7.83f,1.13f),.13f,iron);
        for(float h:{1.f,4.f,7.f})beam(point(span,h,-1.13f),point(span,h+2.7f,1.13f),.095f,pearl);
        beam(point(0,7.83f,0),point(0,7.83f,1.13f),.15f,iron);
        beam(point(0,7.83f,0),point(0,7.31f,0),.18f,brass);
        const V lamp130=branch?rgb(240,168,89):rgb(130,212,220);
        for(float sign130:{-1.f,1.f}){
            beam(point(sign130*.09f,7.34f,0),point(sign130*.33f,6.72f,0),.037f,iron);
            beam(point(sign130*.33f,6.72f,0),point(sign130*.24f,5.90f,0),.048f,brass);
            beam(point(sign130*.24f,5.90f,0),point(0.f,5.66f,0),.04f,pearl);
        }
        beam(point(-.39f,6.72f,0),point(.39f,6.72f,0),.082f,brass);
        beam(point(0,6.64f,0),point(0,5.97f,0),.142f,lamp130,113.f);
        for(int k130=0;k130<36;++k130){
            const V edge0130=direction(float(k130)/36.f),edge1130=direction(float(k130+1)/36.f);
            auto arc130=[&](float r0130,float r1130,V color130,float material130){
                glass(bed(desk+edge0130*r0130,.043f),bed(desk+edge0130*r1130,.043f),
                      bed(desk+edge1130*r1130,.043f),bed(desk+edge1130*r0130,.043f),
                      color130,material130,0.f,1.f,float(branch));
            };
            arc130(.22f,.59f,ink,115.f);
            arc130(.59f,.69f,k130%3?iron:brass,115.f);
            arc130(.69f,.78f,lamp130,113.f);
            m.tri(bed(desk,.041f),bed(desk+edge0130*.22f,.043f),
                  bed(desk+edge1130*.22f,.043f),brass,115.f);
        }
        if(!branch){
            // Seven leaves of the original passenger register. Deep blue
            // enamel, chained ivory faces and forked tips read as pages,
            // while the violet gap between each strip remains visible.
            for(int j=0;j<7;++j){
                const float u=.24f+.43f*j,bottom=5.75f+.12f*std::abs(3-j);
                beam(point(u,bottom,-1.13f),point(u,7.83f,-1.13f),.108f,pearl);
                beam(point(u,bottom,-1.13f),point(u,bottom+.35f,-1.13f),.126f,hue,113);
                const float width129=.171f-.011f*float(std::abs(3-j));
                const float top129=7.78f-.035f*float(std::abs(3-j));
                const float offset129=-1.248f;
                const V register129=rgb(62,106,135),page129=rgb(190,203,202),shale129=rgb(47,59,84);
                beam(point(u,top129-.17f,-1.13f),point(u,top129+.03f,-1.13f),.144f,brass);
                m.quad(point(u-width129,top129-.21f,offset129),point(u+width129,top129-.21f,offset129),
                    point(u+width129,bottom+.30f,offset129-.055f),point(u-width129,bottom+.30f,offset129-.055f),register129,115.f);
                m.quad(point(u-width129*.72f,top129-.31f,offset129-.003f),point(u+width129*.72f,top129-.31f,offset129-.003f),
                    point(u+width129*.72f,top129-.74f,offset129-.022f),point(u-width129*.72f,top129-.74f,offset129-.022f),page129,115.f);
                for(int row129=0;row129<3;++row129){
                    const float rowY129=top129-.38f-.078f*float(row129);
                    const float cut129=width129*(row129==2?.28f:.56f);
                    beam(point(u-cut129,rowY129,offset129-.025f),point(u+cut129,rowY129,offset129-.025f),
                        .014f,shale129);
                }
                m.tri(point(u-width129,bottom+.30f,offset129-.055f),point(u,bottom+.30f,offset129-.055f),
                    point(u-width129*.76f,bottom+.105f,offset129-.063f),register129,115.f);
                m.tri(point(u,bottom+.30f,offset129-.055f),point(u+width129,bottom+.30f,offset129-.055f),
                    point(u+width129*.76f,bottom+.105f,offset129-.063f),register129,115.f);
            }
        }else{
            // The pendant repeats the physical pad, not an independently timed
            // ornament. The inlay shares the same phase, open sector, lock and
            // draining hold ring as the metalwork under the player's feet.
            auto clock129=[&](float turn129,float radius129,float depth129){
                const V spoke129=direction(turn129);
                return point(.7f+spoke129.x*radius129,6.44f+spoke129.z*radius129,-1.13f-depth129);
            };
            const V face129=rgb(28,51,79),tide129=rgb(113,171,184);
            for(int k129=0;k129<100;++k129){
                const float u129=float(k129)/100.f,v129=float(k129+1)/100.f;
                const float band129=u129>=ArchiveDialOpen&&u129<ArchiveDialClose?1.f:0.f;
                // Increasing phase runs clockwise seen from the southern pad.
                // Every vertex on one radial edge receives the same phase.
                glass(clock129(u129,.087f,.02f),clock129(u129,.655f,.02f),
                      clock129(v129,.655f,.02f),clock129(v129,.087f,.02f),
                      face129,112.f,u129,v129,2.f);
                glass(clock129(u129,.70f,.024f),clock129(u129,.866f,.024f),
                      clock129(v129,.866f,.024f),clock129(v129,.70f,.024f),
                      tide129,112.f,u129,v129,band129);
                auto rim129=[&](float lo129,float hi129,V color129){
                    m.quad(clock129(u129,lo129,.031f),clock129(u129,hi129,.031f),
                           clock129(v129,hi129,.031f),clock129(v129,lo129,.031f),color129,115.f);
                };
                rim129(.655f,.70f,k129%5?iron:pearl);
                rim129(.866f,.916f,k129%5?brass:pearl);
                m.tri(point(.7f,6.44f,-1.22f),clock129(u129,.092f,.032f),
                    clock129(v129,.092f,.032f),brass,115.f);
            }
            // Four tangs key the dial into the existing copper teeth.
            for(int k129=0;k129<4;++k129){
                const float turn129=k129*.25f;
                beam(clock129(turn129,.895f,.01f),clock129(turn129,1.053f,0.f),.047f,brass);
            }
            // Graduated tide hoop suspended over the eastern receiver.
            auto hoop=[&](int j,float r){
                const V v=direction(j/32.f);
                return point(.7f+v.x*r,6.44f+v.z*r,-1.13f);
            };
            for(int j=0;j<32;++j){
                beam(hoop(j,1.4f),hoop(j+1,1.4f),.081f,brass);
                if(j%2==0)beam(hoop(j,1.38f),hoop(j,j%8==0?.95f:1.18f),.054f,hue,113);
                // Outside the graduated ring only: copper hood and rust-red
                // enamel backing. The live needle and gold sector are separate.
                if(j<8||j>=24){
                    const V bronze129=rgb(146,88,61),oxide129=rgb(101,65,73);
                    const V a129=hoop(j,1.47f),b129=hoop(j+1,1.47f);
                    const V c129=hoop(j+1,1.76f),d129=hoop(j,1.76f);
                    m.quad(a129,b129,c129,d129,j%4==0?bronze129:oxide129,115.f);
                    beam(d129,c129,.031f,brass);
                    if(j%4==0)beam(a129,d129,.025f,pearl);
                }
            }
        }
    }
}
// A viewing room built ON the existing north hoist, not across the lane.
 // The veil answers the route: open to the western sea, or a folded baffle
 // screening the inner rail. All new work stays above the original lintel.
inline void wardWindows110(const WardJoinery& jig110,V sill110,int route110){
    const V case110=rgb(41,63,78),silk110=rgb(177,194,182),band110=rgb(182,113,73);
    const V sky110=rgb(75,117,147),lamp110=rgb(255,209,126),fold110=rgb(85,127,139);
    auto point110=[&](float dx110,float dy110,float dz110){return sill110+V{dx110,dy110,dz110};};
    jig110.block(point110(0,.32f,0),3.25f,.08f,.68f,case110);
    jig110.block(point110(0,.44f,0),3.21f,.04f,.62f,band110);
    jig110.block(point110(0,1.21f,0),3.07f,.73f,.445f,case110);
    for(float side110:{-1.f,1.f}){
        const V heel110=point110(side110*2.96f,.26f,0);
        jig110.beam(heel110,point110(side110*2.96f,2.18f,0),.105f,.58f,jig110.steel);
        jig110.block(point110(side110*2.97f,1.99f,0),.181f,.08f,.67f,band110);
        for(int room110=-1;room110<2;room110++){
            const float c110=float(room110)*1.89f;
            const auto at110=[&](float x110,float y110,float z110){
                return point110(x110+c110,y110,z110*side110);
            };
            jig110.block(at110(0,1.16f,.504f),.825f,.591f,.060f,
                route110?lamp110:sky110,route110?97.f:98.f);
            jig110.block(at110(0,1.678f,.587f),.837f,.035f,.038f,jig110.copper);
            jig110.block(at110(0,.571f,.608f),.88f,.044f,.152f,jig110.trim);
            for(float k110:{-1.f,1.f}){
                jig110.block(at110(k110*.831f,1.17f,.574f),.038f,.654f,.053f,jig110.shell);
            }
            // Three bed numbers read as single, double and triple brass pins.
            for(int pin110=0;pin110<room110+2;++pin110)jig110.block(
                at110(float(pin110)*.119f-float(room110+1)*.0595f,1.846f,.51f),.027f,.074f,.038f,jig110.copper);
            const bool sea110=room110==-1&&route110==1;
            const float pleat110=sea110?.047f:route110==2?.258f:.178f;
            for(int stripe110=0;stripe110<6;++stripe110){
                const float u110=-.78f+pleat110*(float(stripe110)+.5f);
                const float len110=stripe110%2?.48f:.506f;
                jig110.block(at110(u110,1.63f-len110,stripe110%2?.603f:.648f),
                    pleat110*.495f,len110,.023f,stripe110%2?fold110:silk110);
                if(sea110)jig110.block(at110(u110,1.03f,.684f),pleat110*.5f,.034f,.017f,band110);
            }
            if(sea110){
                jig110.block(at110(.14f,.70f,.69f),.154f,.062f,.09f,band110);
                jig110.block(at110(.14f,.88f,.69f),.092f,.133f,.06f,lamp110,99);
                jig110.block(at110(.14f,1.027f,.69f),.135f,.032f,.11f,case110);
            }
        }
        jig110.beam(point110(-3.35f,2.048f,side110*.79f),point110(3.35f,2.048f,side110*.79f),
            .075f,.048f,band110);
    }
    // Hospital sailcloth drains out over both facades. Keep all three
    // lamps and the route-specific folds clear beneath its scalloped edge.
    for(float side120:{-1.f,1.f}){
        auto sail120=[&](float x,float depth,float drop){
            return point110(x,2.12f-.19f*depth-drop,side120*(.68f+.81f*depth));
        };
        for(int k120=0;k120<12;++k120){
            const float a120=-3.18f+.53f*k120,b120=a120+.53f;
            const V cloth120=k120%4==0?rgb(183,202,191):k120%2?rgb(72,127,141):rgb(91,145,151);
            for(int j120=0;j120<2;++j120){
                const float u120=j120*.5f,v120=u120+.5f;
                const V a=sail120(a120,u120,.018f*u120),b=sail120(b120,u120,.018f*u120);
                const V c=sail120(b120,v120,.018f*v120),d=sail120(a120,v120,.018f*v120);
                if(side120>0)jig110.mesh.quad(a,d,c,b,cloth120);
                else jig110.mesh.quad(a,b,c,d,cloth120);
            }
            const float l120=side120>0?b120:a120,r120=side120>0?a120:b120;
            jig110.mesh.quad(sail120(l120,1,.018f),sail120(r120,1,.018f),
                sail120(r120,1,.097f),sail120(l120,1,.097f),cloth120*.77f);
            jig110.mesh.tri(sail120(l120,1,.097f),sail120(r120,1,.097f),
                sail120((a120+b120)*.5f,1,.14f),cloth120*.77f);
        }
        for(float u120:{-3.08f,3.08f})
            jig110.beam(point110(u120,1.54f,.56f*side120),sail120(u120,1,.053f),.031f,.033f,band110);
    }
    jig110.block(point110(0,1.999f,0),3.37f,.07f,.817f,jig110.trim);
    jig110.block(point110(0,2.104f,0),3.12f,.035f,.612f,jig110.steel);
}
inline Mesh makeWardStation(bool northBank,int route110=0){
    Mesh wardMesh;
    const WardJoinery join{wardMesh};
    const Stop& desk=rescueStops()[northBank?1:0];
    // Offset the stretcher hoist away from both escort lanes and the parked pod.
    const float gateZ=desk.z+(northBank?3.65f:-1.55f);
    const float gateY=std::max(wardGround(desk.x-3.f,gateZ),wardGround(desk.x+3.f,gateZ))+3.28f;
    const V gate{desk.x,gateY,gateZ};
    for(float s:{-1.f,1.f}){
        const V socket=gate+V{3.f*s,0,0};
        join.pile(socket,.11f);
        join.beam(socket-V{0,.95f,0},socket-V{.92f*s,0,0},.079f,.082f,join.steel);
        join.block(socket+V{0,.27f,0},.22f,.13f,.29f,join.copper);
        join.block(socket+V{0,.51f,0},.12f,.14f,.12f,join.glass,97);
    }
    join.block(gate,3.28f,.119f,.22f,join.steel);
    join.block(gate+V{0,.15f,0},3.35f,.06f,.34f,join.trim);
    // Three separate, hooded berth lamps. They become steady at the receiving gate.
    for(int bed=-1;bed<=1;++bed){
        const V cradle=gate+V{bed*.64f,-.21f,0};
        join.block(cradle,.27f,.10f,.26f,join.shell);
        const bool checked110=northBank&&route110!=0;
        join.block(cradle-V{0,.205f,0},.193f,.11f,.19f,checked110?rgb(255,208,123):join.glass,
            northBank?(checked110?99.f:98.f):97.f);
        join.block(cradle-V{0,.336f,0},.215f,.035f,.21f,join.copper);
    }
    if(northBank){
        wardWindows110(join,gate,route110);
        return wardMesh;
    }
    const auto& stop=dawnStops()[1];
    const float deck=wardGround(stop.x,stop.z)+3.87f;
    const V ward{stop.x-1.1f,deck,stop.z-1.12f};
    const V west=ward+V{-3.35f,0,-.92f},rear=ward+V{1.14f,0,4.18f};
    // A cantilevered east end leaves the turn from the ferry and both rescue
    // branches open. The rear truss carries the load back past the footpath.
    join.pile(west,.19f);
    join.pile(west+V{0,0,1.84f},.19f);
    join.pile(rear,.15f);
    join.beam(rear,ward+V{1.14f,0,.91f},.14f,.145f,join.steel);
    join.beam(rear-V{0,1.22f,0},ward+V{1.14f,0,1.1f},.087f,.081f,join.trim);
    for(float s:{-1.f,1.f}){
        join.beam(ward+V{-3.35f,-1.18f,s*.92f},ward+V{-1.6f,0,s*.92f},.1f,.105f,join.trim);
        join.block(ward+V{0,-.11f,s*.95f},3.69f,.12f,.11f,join.steel);
    }
    // Three recessed storeys. Repeated bronze mullions and folded awnings
    // frame the glass on both long elevations and at the ferry-facing end.
    join.block(ward+V{0,1.31f,0},3.47f,1.31f,1.02f,join.steel);
    for(int floorIndex=0;floorIndex<3;++floorIndex){
        const V row=ward+V{0,.44f+.87f*floorIndex,0};
        join.block(row-V{0,.39f,0},3.62f,.08f,1.19f,join.shell);
        for(float s:{-1.f,1.f}){
            const V face=row+V{0,0,s*1.067f};
            for(int bay=0;bay<6;++bay){
                const V pane=face+V{(bay-2.5f)*1.09f,0,0};
                const float lens=floorIndex!=0?96.f:(bay==2||bay==3)?95.f:100.f;
                join.block(pane,.491f,.293f,.055f,join.glass,lens);
                join.block(pane+V{-.28f,0,s*.063f},.021f,.30f,.026f,join.trim);
            }
            join.block(face+V{0,.278f,s*.094f},3.34f,.037f,.12f,join.copper);
            join.block(row+V{s*3.511f,0,0},.06f,.295f,.80f,join.glass,floorIndex?96.f:100.f);
        }
    }
    for(float s:{-1.f,1.f})for(float side:{-1.f,1.f}){
        join.block(ward+V{3.44f*s,1.31f,side*1.03f},.15f,1.35f,.136f,join.trim);
    }
    join.block(ward+V{0,2.68f,0},3.74f,.103f,1.32f,join.shell);
    for(int fin=0;fin<5;++fin)
        join.block(ward+V{-2.66f+fin*.23f,2.92f,0},.074f,.152f,.72f,join.trim);
    // Route a paired, sagging copper bus through the same collars as the gantry.
    const V source=gate+V{-3.f,.25f,0};
    for(float line:{-.073f,.073f}){
        V lastPoint=source+V{line,0,0};
        for(int k=1;k<=7;++k){
            const float f=k/7.f;
            const V nextPoint=mix(source,west,f)+V{line,-1.79f*f*(1.f-f),0};
            join.beam(lastPoint,nextPoint,.049f,.05f,line<0?join.copper:join.glass,line<0?98.f:97.f);
            lastPoint=nextPoint;
        }
    }
    join.block(ward+V{0,-.207f,-1.052f},3.4f,.042f,.046f,join.glass,97);
    return wardMesh;
}
inline V wardPodLocation(const Game& game){
    return game.s.rescueStage==4?rescuePoint(game.s.rescueRoute,4)+V{-2.9f,0,1.f}:game.rescue.at;
}
inline void appendWardPod(Mesh& pod,const Game& game,float clock){
    const WardJoinery join{pod};
    const bool parked=game.s.rescueStage==4;
    const float heading=parked?0.f:game.rescue.yaw;
    const V front{std::sin(heading),0,std::cos(heading)},right{front.z,0,-front.x};
    V anchor=wardPodLocation(game);
    float surface=std::max(WATER,wardGround(anchor.x,anchor.z));
    for(float sign:{-1.f,1.f})for(float side:{-1.f,1.f}){
        const V foot=anchor+front*(sign*1.06f)+right*(side*.67f);
        surface=std::max(surface,wardGround(foot.x,foot.z));
    }
    anchor.y=surface+(parked?.86f:1.09f+.085f*std::sin(clock*4.1f));
    const auto p=[&](float x,float y,float z){return anchor+right*x+front*z+V{0,y,0};};
    const V lamp=parked?rgb(255,208,123):game.rescue.integrity<35?rgb(255,100,89):rgb(145,237,255);
    // Taper both ends of the pressure hull. The raised ribs retain three
    // separate hoods; all glass, runners and signal lamps use one rigid frame.
    constexpr float stations[]={-1.73f,-1.43f,-1.28f,-.52f,-.39f,.37f,.50f,1.26f,1.40f,1.77f};
    constexpr float scales[]={.43f,.92f,1,1,1,1,1,1,.93f,.34f};
    V rings[10][12];
    for(int j=0;j<10;++j)for(int k=0;k<12;++k){
        const float angle=2.f*PI*k/12.f,scale=scales[j];
        rings[j][k]=p(.79f*std::cos(angle)*scale,.66f*std::sin(angle)*scale,stations[j]);
    }
    for(int k=0;k<12;++k){
        const int q=(k+1)%12;
        pod.tri(p(0,0,stations[0]),rings[0][q],rings[0][k],join.steel,98);
        pod.tri(p(0,0,stations[9]),rings[9][k],rings[9][q],join.shell,98);
        for(int j=0;j<9;++j){
            const bool hood=j==2||j==4||j==6;
            const V paint=k>=7&&k<=10?join.steel:hood&&k<6?(k<2||k>3?join.glass:join.trim):join.shell;
            pod.quad(rings[j][k],rings[j][q],rings[j+1][q],rings[j+1][k],paint,98);
        }
    }
    for(float side:{-1.f,1.f}){
        const float x=side*.81f;
        join.beam(p(x,-.39f,-1.36f),p(x,-.39f,1.36f),.119f,.136f,join.steel);
        join.beam(p(x,-.525f,-1.23f),p(x,-.525f,1.23f),.078f,.035f,lamp,99);
        for(float z:{-1.28f,-.452f,.435f,1.25f})
            join.beam(p(x,-.39f,z),p(side*.696f,.08f,z),.063f,.059f,join.copper);
        for(float z:{-.90f,-.01f,.88f})
            join.beam(p(x,0,z-.21f),p(x,0,z+.21f),.039f,.044f,lamp,99);
    }
    join.beam(p(0,0,1.742f),p(0,0,1.791f),.19f,.051f,lamp,99);
    join.beam(p(0,0,-1.713f),p(0,0,-1.756f),.21f,.063f,lamp,99);
}
// Archive furniture follows makeArchive's 1.25 m tiles and their SW-NE
// diagonal. This matters for the flush tracks and the two ends of each sill.
inline float archiveCastGround(float x,float z){
    constexpr float pitch=1.25f;
    const float x0=-60.f+pitch*std::floor((x+60.f)/pitch);
    const float z0=-38.f+pitch*std::floor((z+38.f)/pitch);
    const float u=(x-x0)/pitch,v=(z-z0)/pitch;
    return archiveTerrain(x0,z0)*(1.f-std::max(u,v))+
        archiveTerrain(x0+pitch,z0+pitch)*std::min(u,v)+
        (u<v?archiveTerrain(x0,z0+pitch)*(v-u):archiveTerrain(x0+pitch,z0)*(u-v));
}
// 105 bronze/porcelain, 106 and 107 originals, 108 verdict, 109 pilot
// glass, 110 floating key. Reuse the closed-section beams of the ward.
struct ArchiveCast {
    WardJoinery jig;
    const V ink=rgb(54,53,81),bronze=rgb(191,132,83),rim=rgb(236,197,133);
    const V enamel=rgb(181,170,192),paper=rgb(245,222,184);
    void bar(V a,V b,float w,float d,V tint,float mat=105.f)const{
        jig.beam(a,b,w,d,tint,mat);
    }
    void box(V at,float w,float h,float d,V tint,float mat=105.f)const{
        jig.block(at,w,h,d,tint,mat);
    }
    void leg(V top,float w)const{
        const V foot{top.x,archiveCastGround(top.x,top.z),top.z};
        box(foot,w+.09f,.22f,w+.09f,ink);
        box(foot+V{0,.23f,0},w+.044f,.04f,w+.044f,bronze);
        bar(foot+V{0,.24f,0},top,w,w,enamel);
    }
};
inline Mesh makeArchiveCounter(bool opened,int allocation){
    Mesh m;
    const ArchiveCast c{{m}};
    const auto& stop=archiveStops()[1];
    const V center{stop.x-.96f,archiveCastGround(stop.x,stop.z)+.94f,stop.z+1.46f};
    const auto p=[&](float x,float y,float z){return center+V{x,y,z};};
    const V receipt=archiveDocket(allocation).color;
    // Keep the southeast corner open to the companion and the central path.
    // Four chased uprights carry the receiving window and the sloped hood.
    for(float s:{-1.f,1.f}){
        for(float t:{-1.f,1.f})c.leg(p(s*1.41f,0,t*.38f),.082f);
        c.box(p(s*1.41f,1.14f,.38f),.086f,1.14f,.088f,c.ink);
        c.box(p(s*1.41f,1.12f,.28f),.033f,1.12f,.035f,c.bronze);
        c.bar(p(s*1.41f,1.57f,.39f),p(s*1.41f,2.13f,-.48f),.057f,.058f,c.bronze);
        c.bar(p(s*1.41f,2.25f,.57f),p(s*1.41f,2.11f,-.67f),.094f,.066f,c.ink);
    }
    c.bar(p(0,2.34f,.60f),p(0,2.19f,-.75f),1.68f,.069f,c.enamel);
    c.box(p(0,2.16f,-.752f),1.72f,.077f,.046f,c.bronze);
    c.box(p(0,2.075f,-.72f),1.36f,.019f,.029f,receipt,109);
    c.box(p(0,0,0),1.63f,.095f,.61f,c.ink);
    c.box(p(0,.096f,0),1.65f,.042f,.64f,c.rim);
    c.box(p(0,.86f,.447f),1.31f,.73f,.068f,c.ink);
    for(int file=0;file<6;++file){
        const float x=(file-2.5f)*.414f;
        c.box(p(x,1.365f,.27f),.196f,.16f,.17f,file%2?c.enamel:c.bronze);
        c.box(p(x,1.36f,.062f),.074f,.03f,.046f,c.ink);
    }
    for(float x:{-1.26f,0.f,1.26f})
        c.box(p(x,.645f,.17f),.046f,.515f,.27f,c.bronze);
    c.box(p(0,1.15f,.12f),1.32f,.055f,.33f,c.enamel);
    // One fresh ribbon on a feed roller; the allocation hue follows the
    // docket, never the later key decision. The folded tail clears the tray.
    c.bar(p(-1.14f,.943f,.063f),p(-.115f,.943f,.063f),.11f,.10f,c.ink);
    c.bar(p(-1.f,.943f,.063f),p(-.26f,.943f,.063f),.124f,.111f,c.paper);
    c.bar(p(-.63f,.97f,-.061f),p(-.63f,.43f,-.28f),.345f,.013f,c.paper);
    c.bar(p(-.63f,.43f,-.28f),p(-.63f,.208f,-.576f),.345f,.013f,c.paper);
    for(int row=0;row<5;++row){
        const float f=.13f+row*.165f;
        const V lineAt=p(-.63f,.97f-.54f*f,-.083f-.219f*f);
        c.box(lineAt,.259f-.022f*(row%3),.014f,.009f,row?c.ink:receipt,row?105.f:109.f);
    }
    c.box(p(-.63f,.177f,-.52f),.42f,.036f,.107f,c.ink);
    c.box(p(-.63f,.18f,-.63f),.31f,.021f,.014f,receipt,109);
    // The old envelope sits forward in a brass rack. Lift the actual flap
    // and expose the witnessed leaf only once ArchiveConsent was written.
    c.box(p(.63f,.281f,-.19f),.54f,.138f,.31f,c.ink);
    c.box(p(.63f,.409f,-.19f),.55f,.042f,.32f,c.bronze);
    c.box(p(.63f,.68f,-.27f),.465f,.253f,.055f,c.paper);
    const V wax=rgb(173,60,57);
    if(opened){
        c.box(p(.63f,.906f,-.237f),.394f,.195f,.018f,rgb(253,242,218));
        for(int row=0;row<2;++row)
            c.box(p(.59f+.09f*row,.994f+.067f*row,-.262f),.23f,.012f,.012f,c.ink);
        m.tri(p(.17f,.929f,-.214f),p(.63f,1.09f,-.125f),p(1.09f,.929f,-.214f),c.rim,105);
    }else{
        m.tri(p(.17f,.926f,-.329f),p(1.09f,.926f,-.329f),p(.63f,.603f,-.383f),c.rim,105);
        for(int j=0;j<10;++j){
            const auto stamp=[&](float a,float z){return p(.63f+.104f*std::cos(a),.663f+.104f*std::sin(a),z);};
            const float a=2.f*PI*j/10.f,b=2.f*PI*(j+1)/10.f;
            m.quad(stamp(a,-.323f),stamp(b,-.323f),stamp(b,-.41f),stamp(a,-.41f),wax,105);
            m.tri(stamp(b,-.41f),stamp(a,-.41f),p(.63f,.663f,-.427f),wax,105);
        }
    }
    c.box(p(.63f,.478f,-.372f),.508f,.047f,.045f,c.bronze);
    return m;
}
inline Mesh makeArchiveControlRing(){
    Mesh m;
    const ArchiveCast c{{m}};
    const auto& stop=archiveStops()[4];
    const float ground=archiveCastGround(stop.x,stop.z);
    const auto at=[&](float a,float radius,float h,bool low){
        const float x=stop.x+radius*std::sin(a),z=stop.z-radius*std::cos(a);
        return V{x,(low?archiveCastGround(x,z):ground)+h,z};
    };
    // Six yokes hang from the original full arch at z=62. The long back
    // stays cantilever out over the floor without any pillars in the duel.
    constexpr float crown=5.88f;
    const float archZ=62.f;
    for(float side:{-1.f,1.f}){
        const float x=side*3.08f;
        const V hook{x,archiveTerrain(0,archZ)+12.5f*std::sqrt(1.f-x*x/196.f)-.48f,archZ+.16f};
        const V fork{x,ground+crown+1.06f,stop.z};
        c.box(hook,.19f,.29f,.27f,c.bronze);
        c.bar(hook,fork,.098f,.091f,c.ink);
        c.bar(hook+V{0,.28f,0},fork+V{0,.135f,0},.035f,.035f,c.rim);
        c.bar(fork-V{0,0,2.03f},fork+V{0,0,2.03f},.083f,.094f,c.enamel);
        for(float z:{-1.88f,0.f,1.88f}){
            const V lug=at(side*std::acos(-z/3.10f),3.10f,crown+.14f,false);
            c.bar(fork+V{0,0,z},lug,.059f,.061f,c.bronze);
            c.box(lug,.164f,.098f,.15f,c.ink);
        }
    }
    // A raised, chamfered channel on the floor and a matching suspended
    // collector. Glass is physically inset between the two edge mouldings.
    for(bool low:{false,true})for(int j=0;j<46;++j){
        const float a=2*PI*j/46.f,b=2*PI*(j+1)/46.f;
        // Cross the two +52 mm conduit runs without coplanar glass.
        const float h=low?.086f:crown;
        const float bottom=low?-.092f:crown-.209f;
        const auto run=[&](float r0,float h0,float r1,float h1,V color,float mat=105.f){
            m.quad(at(a,r0,h0,low),at(b,r0,h0,low),at(b,r1,h1,low),at(a,r1,h1,low),color,mat);
        };
        run(2.79f,bottom,2.87f,h,c.ink);
        run(2.87f,h,2.96f,h,c.rim);
        run(2.96f,h,3.19f,h-.006f,c.ink);
        run(3.19f,h-.006f,3.32f,h,c.bronze);
        run(3.32f,h,3.41f,bottom,c.ink);
        if(!low){
            run(3.41f,bottom,2.79f,bottom,c.enamel);
            run(3.401f,bottom+.038f,3.352f,bottom+.152f,c.bronze,108);
        }
        const float lo=a+.009f,hi=b-.009f;
        const V tint=ArchiveMastColors[j<23?1:0];
        const float mat=j<23?107.f:106.f;
        const float rise=low?.009f:.036f;
        m.quad(at(lo,2.97f,h+rise,low),at(hi,2.97f,h+rise,low),
               at(hi,3.18f,h+rise,low),at(lo,3.18f,h+rise,low),tint,mat);
        if(!low){
            const V node=at((a+b)*.5f,3.10f,bottom-.047f,false);
            c.box(node,.106f,.059f,.102f,tint,mat);
        }
    }
    // A shallow socket below the key, low enough to step straight across.
    for(int j=0;j<24;++j){
        const float a=2*PI*j/24.f,b=2*PI*(j+1)/24.f;
        m.quad(at(a,.63f,.015f,true),at(b,.63f,.015f,true),at(b,.78f,.086f,true),at(a,.78f,.086f,true),c.bronze,105);
        m.quad(at(a,.78f,.086f,true),at(b,.78f,.086f,true),at(b,.92f,.082f,true),at(a,.92f,.082f,true),c.rim,108);
        m.quad(at(a,.92f,.082f,true),at(b,.92f,.082f,true),at(b,1.f,-.06f,true),at(a,1.f,-.06f,true),c.ink,105);
    }
    return m;
}
inline Mesh makeArchiveDecisionKey(){
    Mesh m;
    const ArchiveCast c{{m}};
    const auto& stop=archiveStops()[4];
    const V origin{stop.x,floorAt(4,stop.x,stop.z)+2.30f,stop.z};
    const V axis{.90045f,.43497f,0},up{-.43497f,.90045f,0};
    const V gold=rgb(255,218,141);
    const auto loop=[&](float a){return origin+axis*(.171f*std::cos(a)-.34f)+up*(.171f*std::sin(a));};
    for(int j=0;j<16;++j)
        c.bar(loop(2*PI*j/16.f),loop(2*PI*(j+1)/16.f),.039f,.04f,gold,110);
    c.bar(origin-axis*.18f,origin+axis*.56f,.048f,.046f,gold,110);
    for(float x:{.32f,.52f})c.bar(origin+axis*x,origin+axis*x-up*.17f,.046f,.046f,gold,110);
    return m;
}
// Cast beside the horn barrel on the same footing. The cinematic and
// the normal walk-up use the same physical socket.
inline V archiveSeaLamp105(){
    const auto& anchor105=archiveStops()[7];
    return {anchor105.x-.82f,archiveCastGround(anchor105.x-1.64f,anchor105.z+1.86f)+2.97f,anchor105.z+1.86f};
}
inline Mesh makeArchiveSeaHorn(){
    Mesh m;
    const ArchiveCast c{{m}};
    const auto& stop=archiveStops()[7];
    const V top{stop.x-1.64f,archiveCastGround(stop.x-1.64f,stop.z+1.86f)+2.24f,stop.z+1.86f};
    c.leg(top,.163f);
    c.box(top,.37f,.156f,.52f,c.ink);
    const V lens105=archiveSeaLamp105(),foot105=lens105-V{0,.28f,0};
    c.bar(top+V{.18f,.04f,0},foot105,.043f,.055f,c.bronze);
    c.bar(foot105,lens105,.042f,.045f,c.rim);
    c.box(lens105,.087f,.115f,.081f,rgb(249,208,137));
    for(float sign105:{-1.f,1.f})
        c.box(lens105+V{0,.124f*sign105,0},.13f,.024f,.12f,c.bronze);
    const V axis=unit({.34f,.22f,1.f}),side=unit(cross({0,1,0},axis)),up=cross(axis,side);
    const V head=top+V{0,.50f,0};
    for(float s:{-1.f,1.f}){
        c.bar(top+side*(s*.29f),head+side*(s*.29f),.068f,.081f,c.bronze);
        c.bar(head+side*(s*.20f),head+side*(s*.40f),.092f,.09f,c.rim);
    }
    const auto bell=[&](float a,float t,float radius){
        return head+axis*t+(side*std::cos(a)+up*std::sin(a))*radius;
    };
    for(int j=0;j<20;++j){
        const float a=2*PI*j/20.f,b=2*PI*(j+1)/20.f;
        const auto wall=[&](float t,float r,float t1,float r1,V color,float mat=105.f){
            m.quad(bell(a,t,r),bell(b,t,r),bell(b,t1,r1),bell(a,t1,r1),color,mat);
        };
        wall(-.71f,.184f,-.48f,.30f,c.bronze);
        wall(-.48f,.30f,-.38f,.30f,c.rim,108);
        wall(-.38f,.30f,.26f,.254f,c.enamel);
        wall(.26f,.254f,.83f,.424f,c.bronze);
        wall(.83f,.424f,1.19f,.732f,c.rim);
        wall(1.19f,.732f,1.19f,.656f,c.bronze);
        wall(1.19f,.656f,.83f,.368f,c.ink);
        wall(.83f,.368f,.26f,.179f,c.bronze);
        m.tri(bell(a,.26f,.179f),bell(b,.26f,.179f),head+axis*.26f,c.ink,105);
        m.tri(bell(b,-.71f,.184f),bell(a,-.71f,.184f),head-axis*.71f,c.rim,108);
    }
    return m;
}
// Two distinct silhouettes at the south landing. The reserve receiver
// clamps to the existing west bluff. Its gauges face the open beach.
inline Mesh makeRecallBuoy(){
    Mesh mesh;
    const WardJoinery rig{mesh};
    const auto& stop=recallStops()[0];
    const V normal=unit({.84f,0,.54f}),across{normal.z,0,-normal.x};
    const float x=stop.x-.38f,z=stop.z-.04f;
    const V root{x,shoreSurfaceGrid().height(x,z),z};
    const V dark=rgb(33,56,66),ceramic=rgb(179,211,194),bronze=rgb(191,133,73);
    const V signal=rgb(136,228,249),rim=rgb(80,127,129);
    const auto p=[&](float u,float h,float v){return root+across*u+V{0,h,0}+normal*v;};
    const auto strip=[&](float u,float half,float h,float v,float t,float d,V tint,float mat=120.f){
        rig.beam(p(u-half,h,v),p(u+half,h,v),d,t,tint,mat);
    };
    const auto radial=[&](float angle,float r,float h){
        return p(std::sin(angle)*r,h,std::cos(angle)*r);
    };
    const auto sleeve=[&](float h0,float r0,float h1,float r1,V color,float mat=120.f){
        for(int j=0;j<16;++j){
            const float a=2*PI*j/16.f,b=2*PI*(j+1)/16.f;
            if(r1==0.f)mesh.tri(radial(a,r0,h0),radial(b,r0,h0),p(0,h1,0),color,mat);
            else mesh.quad(radial(a,r0,h0),radial(b,r0,h0),radial(b,r1,h1),radial(a,r1,h1),color,mat);
        }
    };
    // Heel and two braces enter the rock, not the player's eastern approach.
    sleeve(-.28f,.32f,1.15f,.23f,dark);
    sleeve(.88f,.26f,.99f,.26f,bronze);
    for(float s:{-1.f,1.f}){
        rig.beam(root+V{-2.18f,.31f,.47f*s},p(.19f*s,1.23f,0),.063f,.079f,bronze,120);
        rig.beam(p(.19f*s,1.17f,0),p(.55f*s,1.55f,.10f),.066f,.077f,rim,120);
    }
    sleeve(1.10f,.22f,1.46f,.57f,ceramic);
    sleeve(1.46f,.57f,1.59f,.57f,bronze);
    sleeve(1.59f,.57f,1.65f,.31f,dark);
    sleeve(1.65f,.31f,2.96f,.31f,rim);
    // Three independent porcelain channels with four physical glass cells.
    // The copper lug on each rail is fixed at its actual target value.
    strip(0,.546f,2.23f,.265f,.615f,.146f,dark);
    for(int channel=0;channel<3;++channel){
        const float u=(channel-1)*.32f;
        for(int level=1;level<=RecallCapacity;++level){
            const float h=1.59f+.251f*level;
            strip(u,.141f,h,.409f,.112f,.043f,ceramic);
            const size_t start=mesh.vertices.size();
            strip(u,.114f,h,.462f,.084f,.036f,RecallBusColors[channel],121);
            for(size_t i=start;i<mesh.vertices.size();++i){
                mesh.vertices[i].u=float(channel);
                mesh.vertices[i].v=float(level);
            }
        }
        strip(u,.094f,1.704f+.251f*RecallTarget[channel],.475f,.014f,.032f,bronze);
    }
    for(float s:{-1.f,1.f}){
        rig.beam(p(s*.53f,1.57f,.25f),p(s*.53f,2.88f,.25f),.052f,.052f,bronze,120);
        rig.beam(p(s*.53f,2.88f,.25f),p(s*.37f,3.01f,.04f),.052f,.052f,bronze,120);
    }
    strip(0,.598f,2.846f,.32f,.055f,.241f,ceramic);
    sleeve(2.87f,.32f,3.06f,.42f,dark);
    sleeve(3.06f,.42f,3.12f,.278f,bronze);
    sleeve(3.12f,.278f,3.54f,.254f,signal,122);
    sleeve(3.54f,.254f,3.58f,.41f,bronze);
    sleeve(3.58f,.41f,3.78f,.077f,ceramic);
    sleeve(3.78f,.077f,3.91f,0.f,dark);
    for(int j=0;j<4;++j){
        const float a=(.25f+.5f*j)*PI;
        rig.beam(radial(a,.342f,3.085f),radial(a,.342f,3.58f),.027f,.026f,dark,120);
    }
    return mesh;
}
inline Mesh makeGangwayEntryLights(){
    Mesh mesh;
    const WardJoinery rig{mesh};
    const V steel=rgb(61,92,102),brass=rgb(181,129,71),enamel=rgb(161,185,171);
    const V lens=rgb(255,186,94);
    // The two existing landing lamps have their top surfaces at +1.62 m.
    // Extend the caps outboard only, leaving the entire landing open.
    for(float side:{-1.f,1.f}){
        const float x=side*2.43f,z=GangwayShoreZ+3.40f-.42f;
        const V cap{x,surface(x,z)+1.62f,z};
        rig.block(cap+V{0,.054f,0},.154f,.058f,.154f,steel,120);
        const V hook=cap+V{side*.54f,1.15f,0};
        rig.beam(cap+V{0,.092f,0},hook,.074f,.065f,brass,120);
        rig.beam(cap+V{0,.083f,0},cap+V{0,.95f,0},.065f,.069f,steel,120);
        for(int step=0;step<3;++step){
            const float h=.29f+.284f*step,span=.106f+.128f*step;
            const V centre=cap+V{side*span*.5f,h,0};
            rig.block(centre,span*.5f+.075f,.085f,.103f,enamel,120);
            for(float face:{-1.f,1.f})
                rig.block(centre+V{0,0,face*.117f},span*.5f+.032f,.049f,.027f,lens,123);
        }
        rig.beam(cap+V{0,.95f,0},hook,.071f,.078f,steel,120);
        rig.block(hook,.092f,.108f,.097f,brass,120);
        // Short copper-backed lenses on the outer rail, clear of all posts.
        for(int k=0;k<8;++k){
            const float pitch=(GangwayShoreZ-GangwayHatchZ)/8.f;
            const float marker=GangwayHatchZ+(k+.56f)*pitch;
            const auto point=[&](float dz,float height){
                return gangwayPoint(side*(GangwayHalfWidth-.06f),marker+dz)+V{0,height,0};
            };
            rig.beam(point(-.246f,1.013f),point(.246f,1.013f),.061f,.043f,steel,120);
            rig.beam(point(-.182f,1.057f),point(.182f,1.057f),.041f,.024f,lens,123);
        }
    }
    return mesh;
}
// Local metres, with zero at the lower landing and increasing distances
// uphill. Keep the last bend wholly aft of the blocked side of the ramp.
struct WatchDeckInlays{
    Mesh& m;
    static constexpr int sections=16;
    const V bronze=rgb(180,135,84),rim=rgb(65,101,113),black=rgb(26,42,58);
    const V amber=rgb(242,180,99),ice=rgb(139,225,220);
    static constexpr float center=(ShipRamp.west+ShipRamp.east)*.5f;
    void lit(V a,V b,V c,V d,float from,float to,V color)const{
        m.quad(a,b,c,d,color,116);
        const size_t first=m.vertices.size()-6;
        for(size_t k=0;k<6;++k)m.vertices[first+k].u=(k==0||k==1||k==3)?from:to;
    }
    void approach()const{
        constexpr float radius=1.50f;
        const float x=center+radius*2,turn=ShipRamp.aft;
        auto stripe=[&](V a,V b,V n0,V n1,float s0,float s1){
            auto p=[](V at,V side,float d,float h){return at+side*d+V{0,h,0};};
            for(float hand:{-1.f,1.f}){
                const V u=n0*hand,v=n1*hand;
                m.quad(p(a,u,.161f,.009f),p(a,u,.29f,.009f),p(b,v,.29f,.009f),p(b,v,.161f,.009f),black);
                lit(p(a,u,.205f,.016f),p(a,u,.257f,.016f),p(b,v,.257f,.016f),p(b,v,.205f,.016f),s0,s1,ice);
                m.quad(p(a,u,.162f,.017f),p(a,u,.183f,.017f),p(b,v,.183f,.017f),p(b,v,.162f,.017f),bronze);
            }
        };
        const float bend=PI*radius;
        const V axis{1,0,0};
        const float begin=ShipLookout.fore-1.85f;
        stripe({x,0,begin},{x,0,turn},axis,axis,turn-begin-bend,-bend);
        for(int i=0;i<24;++i){
            const float a=i*PI/24.f,b=(i+1)*PI/24.f;
            const V n0{std::cos(a),0,-std::sin(a)},n1{std::cos(b),0,-std::sin(b)};
            const V pivot{center+radius,0,turn};
            stripe(pivot+n0*radius,pivot+n1*radius,n0,n1,a*radius-bend,b*radius-bend);
        }
        // Matching pairs pick out the turn even with the running light off.
        for(float z:{begin-.46f,turn+1.36f,turn+1.12f})
            m.quad({x-.154f,.014f,z},{x-.154f,.014f,z+.075f},
                   {x+.154f,.014f,z+.075f},{x+.154f,.014f,z},bronze);
    }
    void tread(float z,float next,float y,float ny,V deck)const{
        auto at=[&](float x,float t,float offset){return V{x,mix(y,ny,t)+offset,mix(z,next,t)};};
        const float west=ShipRamp.west,east=ShipRamp.east;
        const float port=west+.099f,starboard=east-.206f;
        const V edge=rgb(20,35,49);
        // Three solid panels leave two actual recesses rather than painting a
        // glowing stripe on top of an unbroken tread.
        auto panel=[&](float l,float r,V tint){
            shipDeckSlab(m,at(l,0,0),at(l,1,0),at(r,1,0),at(r,0,0),.19f,tint,edge);
        };
        panel(west,port-.064f,rim);
        panel(port+.064f,starboard-.064f,deck);
        panel(starboard+.064f,east,rim);
        for(float x:{port,starboard}){
            auto channel=[&](float l,float r,float h0,float h1){
                m.quad(at(x+l,0,h0),at(x+l,1,h0),at(x+r,1,h1),at(x+r,0,h1),bronze);
            };
            channel(-.064f,-.043f,0,-.013f);
            channel(.043f,.064f,-.013f,0);
            m.quad(at(x-.043f,0,-.013f),at(x-.043f,1,-.013f),at(x+.043f,1,-.013f),at(x+.043f,0,-.013f),black);
            const float low=.092f,high=.908f;
            lit(at(x-.042f,low,-.007f),at(x+.042f,low,-.007f),at(x+.042f,high,-.007f),at(x-.042f,high,-.007f),
                mix(z,next,low)-ShipRamp.aft,mix(z,next,high)-ShipRamp.aft,ice);
        }
    }
    void landingSign()const{
        const WardJoinery frame{m};
        // Place the sign above the existing railing beside the entrance,
        // not across the travel lane or its jump clearance.
        const float x=ShipRamp.east+1.18f,z=ShipLookout.aft-.055f,y=ShipLookoutHeight+2.26f;
        for(float hand:{-1.f,1.f}){
            const float upright=x+hand*.74f;
            frame.block({upright,ShipLookoutHeight+2.45f,ShipLookout.aft+.08f},.048f,1.585f,.064f,rim,118);
        }
        frame.block({x,y,z},.985f,.40f,.085f,bronze,118);
        frame.block({x,y,z},.928f,.347f,.092f,black,118);
        for(float face:{-1.f,1.f}){
            const bool upper=face<0;
            const V glass=upper?ice:amber;
            auto p=[&](float dx,float dy){return V{x-dx*face,y+dy,z+face*.099f};};
            auto stroke=[&](float ax,float ay,float bx,float by,float size){
                const float len=std::hypot(bx-ax,by-ay);
                const float dx=(by-ay)*size/len,dy=(ax-bx)*size/len;
                m.quad(p(ax+dx,ay+dy),p(ax-dx,ay-dy),p(bx-dx,by-dy),p(bx+dx,by+dy),glass,117);
            };
            if(upper){
                stroke(-.748f,.207f,-.44f,.207f,.036f);
                stroke(-.46f,.231f,-.46f,0,.036f);
                stroke(-.464f,.013f,-.704f,-.025f,.036f);
                stroke(-.704f,-.009f,-.704f,-.201f,.036f);
                stroke(-.738f,-.205f,-.42f,-.205f,.036f);
            }else{
                stroke(-.725f,.102f,-.57f,.214f,.036f);
                stroke(-.58f,.229f,-.58f,-.191f,.036f);
                stroke(-.724f,-.205f,-.437f,-.205f,.036f);
            }
            const float hand=upper?1.f:-1.f;
            for(float side:{-1.f,1.f})stroke(side*.16f,-hand*.04f,0,hand*.157f,.035f);
            stroke(0,-hand*.20f,0,hand*.12f,.031f);
            // Upper viewing slit, lower paired deck stripes.
            if(upper){
                for(int j=0;j<16;++j){
                    const float a=PI*j/8.f,b=PI*(j+1)/8.f;
                    stroke(.56f+.228f*std::cos(a),.128f*std::sin(a),
                           .56f+.228f*std::cos(b),.128f*std::sin(b),.021f);
                }
                stroke(.56f,-.051f,.56f,.051f,.05f);
            }else for(float level:{-.084f,.084f})stroke(.362f,level,.74f,level,.033f);
        }
    }
};
inline Mesh makeShipRamp(){
    Mesh mesh;
    const WatchDeckInlays guide{mesh};
    guide.approach();
    constexpr int sections=WatchDeckInlays::sections;
    const V rail{.61f,.47f,.31f};
    for(int i=0;i<sections;i++){
        const float z=mix(ShipRamp.aft,ShipRamp.fore,float(i)/sections);
        const float next=mix(ShipRamp.aft,ShipRamp.fore,float(i+1)/sections);
        const float y=shipDeckHeight(ShipDeck::Ramp,z),ny=shipDeckHeight(ShipDeck::Ramp,next);
        guide.tread(z,next,y,ny,i%2?V{.145f,.206f,.246f}:V{.16f,.225f,.264f});
        // A paired watch mark on the port tread, flush with the slope.
        // Use the slab endpoints so even the steeper sections stay seated.
        if(i%4==1){
            for(float watchT:{.24f,.54f}){
                const float watchZ=mix(z,next,watchT),watchEnd=mix(z,next,watchT+.116f);
                const float watchY=mix(y,ny,watchT)+.009f,watchHigh=mix(y,ny,watchT+.116f)+.009f;
                mesh.quad({ShipRamp.west+.18f,watchY,watchZ},{ShipRamp.west+.18f,watchHigh,watchEnd},
                          {ShipRamp.west+.48f,watchHigh,watchEnd},{ShipRamp.west+.48f,watchY,watchZ},
                          rgb(190,148,87),2.f);
            }
        }
        const float x=ShipRamp.east-.07f;
        const size_t railStart=mesh.vertices.size();
        shipDeckRail(mesh,{x,y+.88f,z},{x,ny+.88f,next},rail);
        if(i%2==0)shipDeckSlab(mesh,{x-.042f,y+.88f,z-.045f},{x-.042f,y+.88f,z+.045f},
            {x+.042f,y+.88f,z+.045f},{x+.042f,y+.88f,z-.045f},.87f,rail,rail*.63f);
        for(size_t k=railStart;k<mesh.vertices.size();++k)mesh.vertices[k].material=118;
        // Carry the same sequence along the rail
        // where a low, uphill camera sees the side instead of the tread.
        const float edgeX=x-.049f;
        guide.lit({edgeX,y+.817f,z},{edgeX,y+.857f,z},{edgeX,ny+.857f,next},{edgeX,ny+.817f,next},
                  z-ShipRamp.aft,next-ShipRamp.aft,guide.amber);
    }
    return mesh;
}
inline Mesh makeShipLookout(){
    Mesh mesh;
    const float w=ShipLookout.west,e=ShipLookout.east,a=ShipLookout.aft,f=ShipLookout.fore,y=ShipLookoutHeight;
    const V fascia{.064f,.105f,.151f},metal{.193f,.287f,.335f},rail{.76f,.53f,.29f};
    shipDeckSlab(mesh,{w,y,a},{w,y,f},{e,y,f},{e,y,a},ShipLookoutSlab,metal,fascia);
    const size_t upperFrame=mesh.vertices.size();
    for(int i=0;i<5;i++){
        const float z=mix(a+.58f,f-.38f,float(i)/4);
        shipDeckRail(mesh,{w+.36f,y+.014f,z},{e-.35f,y+.014f,z},{.098f,.16f,.20f});
    }
    const auto railing=[&](V from,V to,int posts){
        shipDeckRail(mesh,from+V{0,.89f,0},to+V{0,.89f,0},rail);
        shipDeckRail(mesh,from+V{0,.40f,0},to+V{0,.40f,0},metal);
        for(int i=0;i<=posts;i++){
            const V p=mix(from,to,float(i)/posts)+V{0,.89f,0};
            shipDeckSlab(mesh,p+V{-.048f,0,-.048f},p+V{-.048f,0,.048f},p+V{.048f,0,.048f},
                p+V{.048f,0,-.048f},.89f,rail,fascia);
        }
    };
    railing({ShipRamp.east+.08f,y,a+.08f},{e-.08f,y,a+.08f},7);
    railing({e-.08f,y,a+.08f},{e-.08f,y,f-.08f},4);
    railing({e-.08f,y,f-.08f},{w+.09f,y,f-.08f},8);
    // Self-supporting upper-deck shell. Footprints leave the walkway and the ramp clear.
    const V shell{.122f,.196f,.242f},gunmetal{.047f,.081f,.107f};
    const V panel{.216f,.342f,.379f},trim{.384f,.49f,.50f};
    const V liner{.093f,.147f,.182f},lightGlass{.54f,.93f,.94f};
    const auto block=[&](float x0,float x1,float z0,float z1,float lo,float hi,V face,V edge){
        shipDeckSlab(mesh,{x0,hi,z0},{x0,hi,z1},{x1,hi,z1},{x1,hi,z0},hi-lo,face,edge);
    };
    const float roofBottom=y+4.34f;
    const float port=w-.09f,starboard=e+.10f;
    block(w-.24f,e+.22f,a-.08f,f+.17f,roofBottom,roofBottom+.23f,shell,gunmetal);
    block(w-.23f,w+.02f,a-.06f,f+.10f,y,y+.84f,panel,shell);
    block(w-.23f,w+.02f,a-.06f,f+.10f,y+2.93f,roofBottom,metal,liner);
    block(e-.015f,e+.21f,a-.045f,f+.09f,y+.89f,roofBottom,panel,shell);
    block(w-.22f,e+.21f,f+.075f,f+.30f,y-.05f,y+1.17f,panel,shell);
    // An etched high-water survey plate below the real, unobstructed window.
    {
        const float cx105=Survey116::x,z105=Survey116::z;
        const V blue105=rgb(37,59,72),bronze105=rgb(76,111,118),grid105=rgb(93,131,141),
                brass105=rgb(191,143,93),ivory105=rgb(201,188,151);
        const auto p105=[&](float u,float h,float d){return V{cx105+u,y+h,z105-d};};
        const auto band105=[&](float x0,float x1,float lo,float hi,V c,float d){
            mesh.quad(p105(x1,lo,d),p105(x0,lo,d),p105(x0,hi,d),p105(x1,hi,d),c,18.f);
        };
        const auto trace105=[&](float x0,float h0,float x1,float h1,V c,float d,float rad){
            mesh.quad(p105(x1,h1-rad,d),p105(x0,h0-rad,d),p105(x0,h0+rad,d),p105(x1,h1+rad,d),c,18.f);
        };
        band105(-.85f,.85f,.43f,.982f,bronze105,0.f);
        band105(-.803f,.803f,.473f,.938f,blue105,.002f);
        for(float line105:{.527f,.657f,.787f,.873f})band105(-.742f,.742f,line105,line105+.012f,grid105,.004f);
        constexpr auto& U105=Survey116::u;
        constexpr auto& H105=Survey116::v;
        for(size_t j=1;j<std::size(U105);++j){
            trace105(U105[j-1],H105[j-1]-Survey116::spacing,U105[j],H105[j]-Survey116::spacing,grid105,.007f,.010f);
            trace105(U105[j-1],H105[j-1],U105[j],H105[j],brass105,.009f,.018f);
        }
        for(int j:{2,5,8}){
            band105(U105[j]-.025f,U105[j]+.025f,.499f,.556f,ivory105,.010f);
            band105(U105[j]-.032f,U105[j]+.032f,H105[j]-.028f,H105[j]+.028f,ivory105,.012f);
        }
        for(float x105:{-.767f,.767f}){
            band105(x105-.013f,x105+.013f,.491f,.515f,brass105,.012f);
            band105(x105-.013f,x105+.013f,.893f,.917f,brass105,.012f);
        }
    }
    block(w-.22f,e+.21f,f+.075f,f+.30f,y+3.11f,roofBottom,metal,liner);
    for(int i=0;i<5;i++){
        const float z=mix(a+.04f,f+.07f,float(i)/4);
        const float halfWidth=i==0||i==4?.18f:.105f;
        block(port-.19f,port+.13f,z-halfWidth,z+halfWidth,y+.12f,roofBottom+.04f,trim,gunmetal);
        block(starboard-.10f,starboard+.17f,z-halfWidth,z+halfWidth,y+.46f,roofBottom+.04f,trim,gunmetal);
        block(w+.06f,e-.07f,z-halfWidth,z+halfWidth,roofBottom-.33f,roofBottom+.04f,metal,fascia);
        if(i==4)break;
        const float next=mix(a+.04f,f+.07f,float(i+1)/4);
        block(w-.075f,w+.17f,z+.10f,next-.10f,y+.80f,y+.97f,trim,shell);
        block(w-.075f,w+.12f,z+.10f,next-.10f,y+2.83f,y+3.02f,trim,shell);
        block(w+.39f,w+.59f,z+.27f,next-.27f,roofBottom-.14f,roofBottom-.025f,shell,trim);
        block(e-.58f,e-.38f,z+.27f,next-.27f,roofBottom-.14f,roofBottom-.025f,shell,trim);
        // The light glass is a separate emissive surface at the underside of the fixture.
        const float cap=roofBottom-.143f;
        for(float edgeX:{w+.43f,e-.54f}){
            mesh.quad({edgeX,cap,next-.34f},{edgeX,cap,z+.34f},
                {edgeX+.11f,cap,z+.34f},{edgeX+.11f,cap,next-.34f},lightGlass,2);
        }
        block(e-.105f,e+.012f,z+.20f,next-.20f,y+1.47f,y+2.54f,shell,gunmetal);
        for(int slot=0;slot<5;slot++){
            const float ventY=y+1.61f+slot*.146f;
            block(e-.113f,e-.101f,z+.32f,next-.34f,ventY,ventY+.025f,gunmetal,gunmetal);
        }
    }
    // A recessed survey chart and slips leave the ventilators, real
    // glass and approach to the railing unobstructed.
    {
        const V backing119=rgb(43,62,72),edge119=rgb(111,112,94),brass119=rgb(172,127,76);
        const V vellum119=rgb(172,164,130),water119=rgb(79,113,125),ink119=rgb(53,83,92);
        const V chalk119=rgb(221,202,156),signal119=rgb(158,80,60);
        const auto q119=[&](float uu119,float vv119,float d119){return V{e-.017f-d119,y+vv119,uu119};};
        const auto plate119=[&](float lo119,float hi119,float b119,float t119,float d119,V c119){
            mesh.quad(q119(lo119,b119,d119),q119(hi119,b119,d119),
                      q119(hi119,t119,d119),q119(lo119,t119,d119),c119);
        };
        const auto pen119=[&](float za119,float ha119,float zb119,float hb119,float d119,float width119,V c119){
            const float dz119=zb119-za119,dh119=hb119-ha119;
            const float inv119=width119/std::max(.001f,std::hypot(dz119,dh119));
            const float nz119=-dh119*inv119,nh119=dz119*inv119;
            mesh.quad(q119(za119-nz119,ha119-nh119,d119),q119(zb119-nz119,hb119-nh119,d119),
                      q119(zb119+nz119,hb119+nh119,d119),q119(za119+nz119,ha119+nh119,d119),c119);
        };
        const float chart119=mix(a+.04f,f+.07f,.375f);
        block(e-.079f,e-.014f,chart119-.608f,chart119+.608f,y+.951f,y+1.437f,edge119,backing119);
        plate119(chart119-.555f,chart119+.555f,.988f,1.398f,.065f,backing119);
        plate119(chart119-.500f,chart119+.494f,1.022f,1.371f,.068f,water119);
        for(int row119=0;row119<3;++row119){
            const float h119=1.060f+static_cast<float>(row119)*.132f;
            plate119(chart119-.482f,chart119+.475f,h119,h119+.008f,.072f,ink119);
        }
        for(int i119=0;i119<7;++i119){
            const float z119=chart119-.446f+static_cast<float>(i119)*.147f;
            plate119(z119,z119+.007f,1.029f,1.362f,.072f,ink119);
        }
        constexpr float z119[]{-.481f,-.372f,-.26f,-.14f,-.045f,.064f,.154f,.265f,.357f,.475f};
        constexpr float h119[]{1.194f,1.185f,1.242f,1.21f,1.283f,1.258f,1.172f,1.163f,1.114f,1.124f};
        for(int i119=1;i119<10;++i119){
            const float zl119=chart119+z119[i119-1],zr119=chart119+z119[i119];
            mesh.quad(q119(zl119,1.357f,.075f),q119(zl119,h119[i119-1],.075f),
                      q119(zr119,h119[i119],.075f),q119(zr119,1.357f,.075f),vellum119);
            pen119(zl119,h119[i119-1],zr119,h119[i119],.078f,.010f,chalk119);
        }
        pen119(chart119-.317f,1.106f,chart119-.053f,1.177f,.082f,.010f,chalk119);
        pen119(chart119-.053f,1.177f,chart119+.226f,1.070f,.082f,.010f,chalk119);
        for(float dot119:{-.317f,-.053f,.226f}){
            const float v119=dot119<-.1f?1.106f:dot119>0.f?1.070f:1.177f;
            plate119(chart119+dot119-.019f,chart119+dot119+.019f,v119-.019f,v119+.019f,.086f,signal119);
        }
        block(e-.10f,e-.065f,chart119-.574f,chart119+.573f,y+.972f,y+1.013f,brass119,edge119);
        const float file119=mix(a+.04f,f+.07f,.625f);
        block(e-.069f,e-.014f,file119-.53f,file119+.53f,y+.950f,y+1.375f,edge119,backing119);
        plate119(file119-.485f,file119+.485f,.981f,1.344f,.055f,backing119);
        for(int i119=0;i119<3;++i119){
            const float u119=file119+static_cast<float>(i119-1)*.296f;
            const float top119=1.312f-.028f*static_cast<float>(i119%2);
            plate119(u119-.093f,u119+.093f,1.072f,top119,.059f,vellum119);
            for(int line119=0;line119<3;++line119){
                const float k119=top119-.038f-.032f*static_cast<float>(line119);
                plate119(u119-.059f,u119+.051f,k119,k119+.008f,.063f,ink119);
            }
            block(e-.098f,e-.063f,u119-.104f,u119+.104f,y+1.037f,y+1.134f,brass119,edge119);
        }
    }
    // Twin recessed windows at the forward wall. Negative space reveals the real sky.
    for(float x:{w-.04f,w+2.86f,w+5.76f,w+8.66f,e+.12f}){
        block(x-.12f,x+.12f,f+.01f,f+.33f,y+1.03f,y+3.20f,trim,fascia);
    }
    block(w-.11f,e+.16f,f-.012f,f+.27f,y+1.14f,y+1.30f,trim,gunmetal);
    block(w-.11f,e+.16f,f-.012f,f+.27f,y+2.99f,y+3.16f,trim,gunmetal);
    for(int i=0;i<6;i++){
        const float x=mix(w+.44f,e-.69f,float(i)/5);
        block(x,x+.24f,f+.008f,f+.044f,y+.48f,y+.76f,liner,gunmetal);
    }
    // A low maintenance kick plate sits outside both navigable rails.
    block(e-.045f,e+.13f,a+.16f,f-.18f,y+.01f,y+.19f,trim,shell);
    // Three dogged mullions, with a bronze latch spindle and a ceramic
    // bearing. Keep the sky openings and the inside of the rail clear.
    const V watchBrass=rgb(179,133,79),watchIvory=rgb(207,198,165);
    for(int watchBay=1;watchBay<=3;++watchBay){
        const float watchX=w-.04f+2.90f*watchBay;
        block(watchX-.086f,watchX+.086f,f-.043f,f+.013f,y+1.31f,y+2.965f,trim,metal);
        for(float watchH:{1.41f,2.85f}){
            block(watchX-.117f,watchX+.117f,f-.068f,f-.035f,y+watchH-.067f,y+watchH+.067f,rail,watchBrass);
            block(watchX-.043f,watchX+.043f,f-.079f,f-.065f,y+watchH-.038f,y+watchH+.038f,trim,gunmetal);
        }
        const auto latchPoint=[&](int k,float radius,float depth){
            const float angle=PI*.25f*float(k%8);
            return V{watchX+radius*std::cos(angle),y+1.82f+radius*std::sin(angle),f-depth};
        };
        for(int watchK=0;watchK<8;++watchK){
            mesh.quad(latchPoint(watchK,.149f,.037f),latchPoint(watchK,.149f,.084f),
                      latchPoint(watchK+1,.149f,.084f),latchPoint(watchK+1,.149f,.037f),gunmetal);
            mesh.quad(latchPoint(watchK,.149f,.084f),latchPoint(watchK,.094f,.093f),
                      latchPoint(watchK+1,.094f,.093f),latchPoint(watchK+1,.149f,.084f),watchBrass);
            mesh.tri({watchX,y+1.82f,f-.095f},latchPoint(watchK+1,.094f,.093f),
                     latchPoint(watchK,.094f,.093f),watchIvory);
        }
        block(watchX-.036f,watchX+.036f,f-.13f,f-.092f,y+1.594f,y+1.862f,rail,gunmetal);
    }
    // A short and a long lens share a recessed brass bezel above each
    // starboard vent. Repeat the pair at the central window head.
    for(int watchSlot=0;watchSlot<4;++watchSlot){
        const float watchZ=mix(a+.04f,f+.07f,(float(watchSlot)+.5f)/4.f);
        block(e-.092f,e-.009f,watchZ-.413f,watchZ+.413f,y+2.688f,y+2.966f,trim,gunmetal);
        block(e-.107f,e-.09f,watchZ-.353f,watchZ+.353f,y+2.716f,y+2.93f,rail,watchBrass);
        block(e-.118f,e-.105f,watchZ-.328f,watchZ+.328f,y+2.74f,y+2.906f,metal,liner);
        for(int watchBeat=0;watchBeat<2;++watchBeat){
            const float left=watchZ+(watchBeat?-.029f:-.289f);
            const float right=watchZ+(watchBeat?.289f:-.109f);
            mesh.quad({e-.123f,y+2.77f,left},{e-.123f,y+2.77f,right},
                      {e-.123f,y+2.881f,right},{e-.123f,y+2.881f,left},rgb(202,155,91),2.f);
        }
    }
    const float watchHead=w+5.76f;
    block(watchHead-.623f,watchHead+.623f,f-.094f,f+.082f,y+3.24f,y+3.628f,trim,gunmetal);
    block(watchHead-.56f,watchHead+.56f,f-.113f,f-.091f,y+3.277f,y+3.59f,watchBrass,metal);
    for(int watchBeat=0;watchBeat<2;++watchBeat){
        const float left=watchHead+(watchBeat?-.046f:-.475f);
        const float right=watchHead+(watchBeat?.475f:-.161f);
        mesh.quad({left,y+3.352f,f-.118f},{left,y+3.517f,f-.118f},
                  {right,y+3.517f,f-.118f},{right,y+3.352f,f-.118f},rgb(202,155,91),2.f);
    }
    // The weather side has a shallow reading edge, not a new console.
    // Stay under the old port sill and entirely inside its existing footprint;
    // the open side windows and the forward survey plate are unchanged.
    {
        const V weather=rgb(68,102,115),lip=rgb(147,155,142),joint=rgb(40,63,76),
                brass125=rgb(167,122,77),glaze=rgb(195,182,149),wake=rgb(89,113,114);
        const auto p125=[&](float x,float h,float z){return V{w+x,y+h,z};};
        const auto strip125=[&](float z0,float z1,float x0,float h0,float x1,float h1,V c){
            mesh.quad(p125(x0,h0,z0),p125(x0,h0,z1),p125(x1,h1,z1),p125(x1,h1,z0),c);
        };
        for(int bay=0;bay<4;++bay){
            const float lo=mix(a+.04f,f+.07f,float(bay)/4)+.13f;
            const float hi=mix(a+.04f,f+.07f,float(bay+1)/4)-.13f;
            // A folded sheet closes into the old top rail; return the lower
            // bend to the existing cabin wall so there is no visible gap.
            strip125(lo,hi,.008f,.575f,.081f,.619f,joint);
            strip125(lo,hi,.081f,.619f,.120f,.739f,weather);
            strip125(lo,hi,.120f,.739f,.168f,.783f,lip);
            strip125(lo,hi,.168f,.783f,.166f,.830f,brass125);
            strip125(lo,hi,.166f,.830f,.080f,.835f,weather);
            for(float z:{lo+.080f,hi-.080f}){
                block(w+.017f,w+.105f,z-.044f,z+.044f,y+.566f,y+.656f,wake,joint);
                block(w+.090f,w+.115f,z-.033f,z+.033f,y+.648f,y+.697f,lip,weather);
            }
            if(bay==1||bay==2){
                // The two central bays are the frequently held part of the
                // sill; show hand-worn enamel instead of another sign/arrow.
                for(int wear=0;wear<3;++wear){
                    const float r=mix(lo+.25f,hi-.27f,float(wear)/2.f);
                    strip125(r,r+.094f,.133f,.758f,.158f,.781f,glaze);
                }
            }
        }
        // A kicked-and-repaired heel plate belongs to the original aft
        // railing. Its end stops before the ramp opening, and upper sight
        // lines, feet, raised lamp guides and rail posts are left alone.
        const float x0=ShipRamp.east+.20f,x1=e-.21f,z=a+.080f;
        block(x0,x1,z-.056f,z+.043f,y+.004f,y+.145f,weather,joint);
        block(x0+.016f,x1-.016f,z-.061f,z+.048f,y+.146f,y+.174f,lip,wake);
        block(x0+.02f,x1-.02f,z+.047f,z+.059f,y+.069f,y+.097f,wake,joint);
        for(int n=0;n<7;++n){
            const float x=mix(x0+.093f,x1-.092f,float(n)/6.f);
            block(x-.037f,x+.037f,z+.039f,z+.066f,y+.014f,y+.131f,joint,weather);
            block(x-.017f,x+.017f,z+.061f,z+.074f,y+.082f,y+.115f,brass125,wake);
        }
    }
    for(size_t k=upperFrame;k<mesh.vertices.size();++k)
        if(mesh.vertices[k].material==0)mesh.vertices[k].material=118;
    const WatchDeckInlays guide{mesh};
    guide.landingSign();
    for(float x:{ShipRamp.west+.24f,ShipRamp.east-.24f}){
        const float t=ShipRamp.fore-ShipRamp.aft;
        guide.lit({x-.062f,y+.012f,a},{x+.062f,y+.012f,a},
                  {x+.062f,y+.012f,a+.46f},{x-.062f,y+.012f,a+.46f},t,t+.46f,guide.ice);
    }
    return mesh;
}
inline constexpr std::array<float,2> ShipBulkheadZ{-8.1f,16.9f};
inline unsigned shipBulkheadLockBits(const Game& game){
    return (bit(game.s.crew,0)?0u:1u)|(game.s.reactor?0u:2u);
}
// Forward bulkhead. Fold the beam itself around a recessed drive rail.
// The bottom closes against the existing .27-deep seal. The ends meet the jamb caps.
inline void appendBridgeLintel92(Mesh& mesh,float z,float span,float sill,bool locked){
    const V enamel=rgb(76,121,133),steel=rgb(137,164,169),lip=rgb(161,187,183);
    const V recess=rgb(30,50,67),under=rgb(37,61,73),bronze=rgb(174,131,81);
    const float top=sill+.49f;
    mesh.quad({-span,top,z-.29f},{-span,top,z+.29f},{span,top,z+.29f},{span,top,z-.29f},steel);
    for(float face:{-1.f,1.f}){
        // A half-turn keeps both faces outward, including the slopes of the channel.
        const auto p=[&](float x,float rise,float depth){
            return V{face*x,sill+rise,z+face*depth};
        };
        const auto fold=[&](float y0,float d0,float y1,float d1,V paint){
            mesh.quad(p(-span,y0,d0),p(span,y0,d0),p(span,y1,d1),p(-span,y1,d1),paint);
        };
        fold(0.f,.27f,.036f,.341f,under);
        fold(.036f,.341f,.086f,.341f,enamel);
        fold(.086f,.341f,.115f,.267f,steel);
        fold(.115f,.267f,.367f,.267f,recess);
        fold(.367f,.267f,.395f,.36f,under);
        fold(.395f,.36f,.456f,.36f,steel);
        fold(.456f,.36f,.49f,.29f,lip);
        // Tapered shoes seat in the channel. Only the two bronze dogs change
        // position between the static locked and powered mesh variants.
        const auto shoe=[&](float base,float lean,float half,V paint){
            const auto rim=[&](float width,float low,float high,float depth){
                return std::array<V,4>{p(base-width,low,depth),p(base+width,low,depth),
                    p(base+lean+width,high,depth),p(base+lean-width,high,depth)};
            };
            const auto foot=rim(half,.113f,.369f,.259f);
            const auto crown=rim(half-.023f,.135f,.347f,.348f);
            for(size_t k=0;k<4;++k){
                const size_t n=(k+1u)%4u;
                mesh.quad(foot[k],foot[n],crown[n],crown[k],k==2u?lip:under);
            }
            mesh.quad(crown[0],crown[1],crown[2],crown[3],paint);
        };
        for(float side:{-1.f,1.f}){
            shoe(side*(locked?.135f:.492f),side*.075f,.113f,bronze);
            shoe(side*1.55f,side*.103f,.066f,enamel);
            shoe(side*1.76f,side*.103f,.066f,enamel);
            shoe(side*(span-.19f),-side*.095f,.102f,steel);
        }
    }
}

// An eight-sided metal socket bedded into the post. The rim stands proud of
// the lens, stopping at the old signal plane even on the reverse approach.
inline void appendBridgeLamp92(Mesh& mesh,V centre,float face,V light){
    const auto ring=[&](float w,float h,float clip,float depth){
        const auto p=[&](float x,float y){return centre+V{x*face,y,depth*face};};
        return std::array<V,8>{p(-w+clip,-h),p(w-clip,-h),p(w,-h+clip),p(w,h-clip),
            p(w-clip,h),p(-w+clip,h),p(-w,h-clip),p(-w,-h+clip)};
    };
    const auto mount=ring(.126f,.338f,.057f,.314f);
    const auto bezel=ring(.111f,.320f,.052f,.367f);
    const auto mouth=ring(.084f,.276f,.037f,.367f);
    const auto seat=ring(.076f,.261f,.032f,.338f);
    const auto lens=ring(.069f,.250f,.026f,.352f);
    const V steel=rgb(137,164,169),bronze=rgb(174,131,81),seal=rgb(30,50,67);
    for(size_t i=0;i<8;++i){
        const size_t j=(i+1u)%8u;
        const auto join=[&](const auto& outer,const auto& inner,V paint){
            mesh.quad(outer[i],outer[j],inner[j],inner[i],paint);
        };
        join(mount,bezel,i==4u?steel:seal);
        join(bezel,mouth,i==0u||i==4u?bronze:steel);
        join(mouth,seat,seal);
        join(seat,lens,light*.65f);
    }
    mesh.quad(lens[0],lens[1],lens[2],lens[7],light*.78f,2.f);
    mesh.quad(lens[7],lens[2],lens[3],lens[6],light,2.f);
    mesh.quad(lens[6],lens[3],lens[4],lens[5],mix(light,rgb(236,234,194),.25f),2.f);
}
inline Mesh makeShipBulkhead(unsigned gate,bool locked){
    Mesh mesh;
    const float z=ShipBulkheadZ.at(gate);
    const float edge=gate==0?2.78f:2.99f;
    const float clearSpan=gate==0?2.54f:2.69f;
    const float clearance=3.98f;
    const V shell=rgb(72,98,116),shadow=rgb(36,52,68);
    const V frame=rgb(137,164,169),panel=rgb(76,121,133),seal=rgb(37,61,73);
    const V caution=locked?rgb(240,162,88):rgb(106,221,184);
    const auto slab=[&](float x0,float x1,float z0,float z1,float bottom,float top,V face,V rim){
        shipDeckSlab(mesh,{x0,top,z0},{x0,top,z1},{x1,top,z1},{x1,top,z0},top-bottom,face,rim);
    };
    // Wide lintel and nested jambs. The centre opening is clear in the unlocked state.
    if(gate==1u){
        slab(-edge,-clearSpan,z-.36f,z+.36f,clearance,clearance+.49f,frame,shell);
        slab(clearSpan,edge,z-.36f,z+.36f,clearance,clearance+.49f,frame,shell);
        appendBridgeLintel92(mesh,z,clearSpan,clearance,locked);
    }else slab(-edge,edge,z-.36f,z+.36f,clearance,clearance+.49f,frame,shell);
    slab(-clearSpan,clearSpan,z-.27f,z+.27f,clearance-.095f,clearance,shadow,seal);
    for(float side:{-1.f,1.f}){
        const float jamb=side*(edge+clearSpan)*.5f;
        const float half=(edge-clearSpan)*.5f;
        slab(jamb-half,jamb+half,z-.32f,z+.32f,0.f,clearance,frame,shell);
        const float track=side*(clearSpan+.023f);
        slab(track-.035f,track+.035f,z-.306f,z+.306f,.085f,clearance,seal,shadow);
        slab(jamb-half,jamb+half,z-.41f,z+.41f,0.f,.26f,panel,shadow);
        for(float look:{-1.f,1.f}){
            if(gate==1u){
                appendBridgeLamp92(mesh,{jamb,2.87f,z},look,caution);
                continue;
            }
            const float sign=z+look*.367f;
            mesh.quad({jamb-.069f,2.62f,sign},{jamb+.069f,2.62f,sign},
                {jamb+.069f,3.12f,sign},{jamb-.069f,3.12f,sign},caution,2);
        }
        if(locked){
            const float x0=side<0?-clearSpan+.024f:.034f;
            const float x1=side<0?-.034f:clearSpan-.024f;
            slab(x0,x1,z-.122f,z+.122f,.03f,clearance-.08f,shell,shadow);
            slab(x0+.055f,x1-.055f,z-.146f,z+.146f,.24f,.52f,panel,seal);
            slab(x0+.055f,x1-.055f,z-.146f,z+.146f,3.42f,3.60f,panel,seal);
            for(float look:{-1.f,1.f}){
                const float face=z+look*.153f;
                const float outer=side*(clearSpan-.23f),inner=side*.23f;
                const V base{outer,1.01f,face},lip{inner,1.49f,face};
                mesh.quad(base,lip,lip+V{0,.067f,0},base+V{0,.067f,0},frame);
                const float lamp=side*.24f;
                mesh.quad({lamp-.025f,2.11f,face},{lamp+.025f,2.11f,face},
                    {lamp+.025f,2.36f,face},{lamp-.025f,2.36f,face},caution,2);
            }
        }else{
            // The leaves withdraw into the jambs rather than leaving an empty screen-space card.
            const float outer=side*(clearSpan+.09f);
            slab(outer-.075f,outer+.075f,z-.18f,z+.18f,.07f,clearance-.105f,panel,seal);
        }
    }
    // Recess the gasket behind both leaves and overlap the tracks and sill.
    if(locked)slab(-clearSpan,clearSpan,z-.071f,z+.071f,.015f,clearance-.085f,seal,seal);
    slab(-clearSpan,clearSpan,z-.25f,z+.25f,-.045f,.02f,shadow,seal);
    for(float lane:{-.165f,.165f}){
        const float traceZ=z+lane;
        mesh.quad({-clearSpan+.19f,.026f,traceZ},{-clearSpan+.19f,.026f,traceZ+.025f},
                  {clearSpan-.19f,.026f,traceZ+.025f},{clearSpan-.19f,.026f,traceZ},caution,2);
    }
    return mesh;
}
struct ShoreLandmark{float x,z,size;int frame;};
inline constexpr ShoreLandmark ShoreLandmarks[]{
    {-70,94,11.2f,1},{-65,91,4.8f,0},{-60,92,2.5f,2},{-64,101,3.8f,0},{-56,105,5.4f,3},
    {-77,107,6.9f,3},{-71,114,6.1f,0},{-63,118,1.9f,2},{-79,83,5.6f,0},{-83,65,5.8f,0},
    {78,68,4.5f,0},{86,95,6.3f,3},{85,102,11.5f,1},{88,108,5.2f,0},{99,103,5.8f,0},
    {49,78,2.6f,2},{47,82,4.4f,3},{50,88,2.8f,2},{46,89,5.1f,0},{45,108,3.9f,0},
    {7,-10,2.5f,2},{-13,-18,3.0f,2},{-18,-15,3.6f,0},{6,3,1.9f,2},{11,13,4.1f,0}
};

inline Mesh makeShoreEchoPavilions(){
    Mesh out;
    out.vertices.reserve(21800);
    const V ink=rgb(32,55,72),brass=rgb(192,135,71),ivory=rgb(236,220,177);
    const V slate=rgb(70,99,137),jade=rgb(52,119,120),rust=rgb(174,69,46);
    const V up{0,1,0};
    // Closed, tapered spars with a faceted highlight. A narrow foot sinks
    // into the actual triangle mesh, independent of the interaction floor.
    const auto spar=[&](V a,V b,float r,float endRadius,V paint,float material=0.f){
        const V axis=unit(b-a);
        const V xAxis=unit(cross(axis,std::abs(axis.y)>.86f?V{0,0,1}:up));
        const V zAxis=cross(axis,xAxis);
        const V radial[]={xAxis,(xAxis+zAxis)*.707107f,zAxis,(zAxis-xAxis)*.707107f,
                          xAxis*-1.f,(xAxis+zAxis)*-.707107f,zAxis*-1.f,(xAxis-zAxis)*.707107f};
        for(int i=0;i<8;++i){
            const V p=radial[i],q=radial[(i+1)%8];
            out.quad(a+p*r,a+q*r,b+q*endRadius,b+p*endRadius,paint,material);
            out.tri(a,a+q*r,a+p*r,paint*.82f,material);
            out.tri(b,b+p*endRadius,b+q*endRadius,paint,material);
        }
    };
    for(int index=0;index<2;++index){
        const Stop& stop=shoreStops()[index];
        const bool archive=index==0;
        const auto& site=shoreEchoLayouts()[index];
        const auto& frame=site.frame;
        const auto pt=[&](float u,float y,float v){return frame.point(u,y,v);};
        const V enamel=archive?slate:jade;
        const V light=stop.color;
        constexpr float span=ShoreEchoPavilion::span,depth=ShoreEchoPavilion::depth,lip=ShoreEchoPavilion::lip;
        const auto roof=[&](float u){return site.roof(u);};
        for(const auto& support:site.posts){
            const auto [u,v,y,toe,top]=support;
            const float side=u<0.f?-1.f:1.f,face=v<0.f?-1.f:1.f;
            spar(pt(u,toe,v),pt(u,y+.29f,v),ShoreEchoPost::footRadius,.175f,rgb(105,116,124),26);
            spar(pt(u,y+.26f,v),pt(u,y+.41f,v),.184f,.155f,brass,30);
            spar(pt(u,y+.40f,v),pt(u,top,v),.109f,.075f,enamel,archive?18.f:63.f);
            for(float h:{.46f,.59f,1.18f})
                spar(pt(u,y+h,v),pt(u,y+h+.046f,v),ShoreEchoPost::shaftRadius,
                     ShoreEchoPost::shaftRadius,h>.9f?light:ivory,h>.9f?2.f:0.f);
            spar(pt(u,top-1.02f,v),pt(side*1.91f,roof(side*1.91f)-.08f,v),.055f,.08f,brass);
            spar(pt(u,top-.82f,v),pt(u,top-.09f,face*1.68f),.046f,.068f,brass);
        }
        // Turned book leaves curl away from a central spine. The post has
        // straight folded copper wings with alternating airmail enamel trim.
        constexpr int segments=12;
        for(float side:{-1.f,1.f}){
            for(int k=0;k<segments;++k){
                const float a=side*lip*float(k)/segments,b=side*lip*float(k+1)/segments;
                const float ya=roof(a),yb=roof(b);
                const V drop=up*.16f;
                const V p=pt(a,ya,-2.94f),q=pt(b,yb,-2.94f);
                const V r=pt(b,yb,2.94f),s=pt(a,ya,2.94f);
                const V tone=archive?mix(ivory,rgb(190,210,211),float(k)/segments):jade;
                if(side>0){
                    out.quad(p,s,r,q,tone,archive?26.f:30.f);
                    out.quad(p-drop,q-drop,r-drop,s-drop,enamel,63);
                }else{
                    out.quad(p,q,r,s,tone,archive?26.f:30.f);
                    out.quad(p-drop,s-drop,r-drop,q-drop,enamel,63);
                }
                if(k+1==segments)out.quad(q,r,r-drop,q-drop,brass);
                for(float face:{-1.f,1.f}){
                    const V left=face>0?s:p,right=face>0?r:q;
                    const V edge=archive?ivory:(k%2?rust:ivory);
                    out.quad(left,right,right-drop,left-drop,edge);
                    if(archive){
                        const V shift=frame.along*(face*.009f);
                        for(float h:{.048f,.108f}){
                            const V off=shift-up*h;
                            out.quad(left+off,right+off,right+off-up*.018f,left+off-up*.018f,slate);
                        }
                    }
                }
            }
            const float u=side*span;
            spar(pt(u,roof(u)-.20f,-2.81f),pt(u,roof(u)-.20f,2.81f),.091f,.091f,ink);
            spar(pt(side*lip,roof(side*lip)-.1f,-3.02f),pt(side*lip,roof(side*lip)-.1f,3.02f),.093f,.093f,brass,30);
        }
        spar(pt(0,roof(0)-.10f,-3.08f),pt(0,roof(0)-.10f,3.08f),.137f,.137f,ink);
        // The original world-space marker is .76 of the old 6.05 m rise.
        // Hang the framed miniature on that axis, above both sightlines.
        for(float side:{-1.f,1.f}){
            spar(pt(side*.72f,4.00f,0),pt(side*.72f,roof(side*.72f)-.04f,0),.041f,.041f,brass);
            spar(pt(-.80f,4.60f+side*.59f,0),pt(.80f,4.60f+side*.59f,0),.050f,.050f,brass);
        }
        for(float face:{-1.f,1.f}){
            const float z=face*.031f;
            out.quad(pt(-.72f,4.01f,z),pt(.72f,4.01f,z),pt(.72f,5.19f,z),pt(-.72f,5.19f,z),ink);
            // Recessed catalogue bays on the fascia. One empty upper slot
            // holds just a brass date tab. The post leaves a letter missing.
            const float v=face*depth;
            for(float side:{-1.f,1.f}){
                const float u=side*1.37f;
                const float y=roof(u)-.68f;
                spar(pt(u,y,v),pt(u,roof(u)-.09f,v),.033f,.033f,brass);
                const auto card=[&](float x,float h,float layer){return pt(u+x,y+h,v+face*layer);};
                for(int slot=0;slot<3;++slot){
                    const float x=float(slot-1)*.34f;
                    const float base=archive?0.f:-.12f;
                    const auto panel=[&](float dx,float dy,float w,float h,float layer,V color,float mat=0.f){
                        const V a=card(x+dx-w,base+dy-h,layer),b=card(x+dx+w,base+dy-h,layer);
                        const V c=b+up*(2*h),d=a+up*(2*h);
                        if(face>0)out.quad(a,b,c,d,color,mat);
                        else out.quad(b,a,d,c,color,mat);
                    };
                    panel(0,0,.17f,.265f,0,ink);
                    panel(0,-.24f,.17f,.023f,.012f,brass);
                    if(archive){
                        panel(0,-.10f,.15f,.097f,.015f,slate);
                        if(slot!=1)panel(0,.115f,.15f,.092f,.015f,enamel);
                        panel(0,.114f,.075f,.025f,.025f,slot==1?light:ivory,slot==1?2.f:0.f);
                        panel(0,-.096f,.062f,.021f,.025f,brass);
                    }else if(slot!=1){
                        panel(0,.02f,.144f,.099f,.019f,ivory);
                        out.tri(card(x-.144f,-.001f,.03f),card(x+.144f,-.001f,.03f),
                                card(x,-.12f,.03f),rgb(191,162,120));
                        panel(0,.004f,.024f,.024f,.039f,rust);
                    }
                }
            }
            if(!archive){
                // Folded envelope emblem and round wax seal above each approach.
                const auto mark=[&](float u,float y){return pt(u,y,face*2.96f);};
                spar(mark(0,6.82f),mark(0,6.13f),.036f,.036f,brass);
                out.quad(mark(-.78f,5.37f),mark(.78f,5.37f),mark(.78f,6.23f),mark(-.78f,6.23f),ivory);
                const V offset=frame.along*(face*.035f);
                out.tri(mark(-.78f,6.23f)+offset,mark(.78f,6.23f)+offset,mark(0,5.66f)+offset,rgb(198,157,102));
                spar(mark(0,5.74f),mark(0,5.74f)+offset*2.4f,.124f,.105f,rust);
            }
        }
    }
    // The northern recorders share the pavilion batch and collision feet.
    // Both approaches remain open through the centre of the interaction disc.
    const auto& saltGrid=shoreSurfaceGrid();
    const V saltIce=rgb(171,216,211),saltBone=rgb(226,219,187),seaGlass=rgb(58,142,146);
    const V aerialCoat=rgb(77,76,114),aerialBand=rgb(188,93,59),tar=rgb(44,53,65);
    // Closed square section for the thin truss members and cable segments.
    const auto strut=[&](V a,V b,float radius,V paint,float mat=0.f){
        const V axis=unit(b-a);
        const V across=unit(cross(axis,std::abs(axis.y)>.94f?V{0,0,1}:up))*radius;
        const V reach=cross(axis,across);
        const V section[]={across+reach,reach-across,(across+reach)*-1.f,across-reach};
        for(int k=0;k<4;++k){
            const V u=section[k],v=section[(k+1)%4];
            out.quad(a+u,a+v,b+v,b+u,paint,mat);
        }
        out.quad(a+section[3],a+section[2],a+section[1],a+section[0],paint,mat);
        out.quad(b+section[0],b+section[1],b+section[2],b+section[3],paint,mat);
    };
    for(int index:{2,3}){
        const auto& site=shoreEchoLayouts()[index];
        const bool well=index==2;
        const V glass=shoreStops()[index].color;
        const float lamp=well?93.f:94.f;
        const auto onBank=[&](float u,float v,float lift){
            V at=site.frame.point(u,0,v);
            at.y=saltGrid.height(at.x,at.z)+lift;
            return at;
        };
        const auto polarFoot=[&](float angle,float radius,float lift){
            return onBank(radius*std::cos(angle),radius*std::sin(angle),lift);
        };
        const auto& leftPost=site.posts[0];
        const auto& rightPost=site.posts[1];
        const float mastU=leftPost.u,spanV=(rightPost.v-leftPost.v)*.5f;
        const auto crown=[&](float u,float y,float v){
            return site.frame.point(mastU+u,leftPost.top+y,(leftPost.v+rightPost.v)*.5f+v);
        };
        for(const auto& support:site.posts){
            const auto shaft=[&](float y){return site.frame.point(support.u,y,support.v);};
            const float y=support.ground;
            spar(shaft(support.toe),shaft(y+.28f),ShoreEchoPost::footRadius,.183f,slate,26);
            spar(shaft(y+.27f),shaft(y+.405f),.19f,.116f,brass);
            spar(shaft(y+.39f),shaft(support.top),.112f,.086f,well?jade:aerialCoat);
            for(float band:{.56f,1.24f,2.54f})
                spar(shaft(y+band),shaft(y+band+.115f),.119f,.119f,well?saltBone:aerialBand);
            spar(shaft(y+1.38f),shaft(y+1.68f),.118f,.118f,glass,lamp);
            spar(shaft(support.top-.23f),shaft(support.top+.16f),.12f,.12f,brass);
        }
        strut(crown(0,0,-spanV-.15f),crown(0,0,spanV+.15f),.11f,well?jade:tar);
        if(well){
            // A sealed, walkable glass throat. Chipped crystal wedges,
            // patinated ferrule and nested reflection rings follow the slope.
            constexpr int wedges=36;
            for(int k=0;k<wedges;++k){
                const float a=2.f*PI*k/wedges,b=2.f*PI*(k+1)/wedges;
                const auto ring=[&](float inner,float outer,float h0,float h1,V color,float mat=0.f){
                    out.quad(polarFoot(a,inner,h0),polarFoot(b,inner,h0),
                             polarFoot(b,outer,h1),polarFoot(a,outer,h1),color,mat);
                };
                const float chip=rand01(8791u+unsigned(k)*67u);
                out.tri(onBank(0,0,.025f),polarFoot(b,.32f,.026f),polarFoot(a,.32f,.026f),ink);
                ring(.32f,.59f,.026f,.031f,mix(ink,seaGlass,.22f+.12f*chip));
                ring(.59f,.642f,.031f,.034f,glass,lamp);
                ring(.642f,.91f,.034f,.041f,mix(ink,seaGlass,.57f+.11f*chip));
                ring(.91f,1.14f,.041f,.048f,seaGlass);
                ring(1.14f,1.22f,.048f,.058f,k%6==5?brass:glass,k%6==5?0.f:lamp);
                ring(1.22f,1.34f,.058f,.061f,k%3?ivory:brass);
                const V crystalA=polarFoot(a,1.34f,.061f),crystalB=polarFoot(b,1.34f,.061f);
                const V crystalC=polarFoot(b,1.79f,.031f),crystalD=polarFoot(a,1.79f,.031f);
                const V peak=polarFoot(mix(a,b,.31f+.42f*chip),1.49f+.16f*chip,.068f);
                out.tri(crystalA,crystalB,peak,mix(saltIce,saltBone,chip),26);
                out.tri(crystalB,crystalC,peak,saltIce*.82f);
                out.tri(crystalC,crystalD,peak,mix(saltBone,seaGlass,chip*.63f),26);
                out.tri(crystalD,crystalA,peak,saltIce);
                ring(1.79f,1.84f,.031f,-.066f,slate);
            }
            // Salvaged recorder. Two reels are coupled by a narrow tape
            // bridge inside the old capsule's paired pressure bands.
            strut(crown(0,.81f,-1.31f),crown(0,.81f,1.31f),.074f,brass);
            for(float side:{-1.f,1.f}){
                const float reelV=side*.595f;
                strut(crown(0,.015f,side*spanV),crown(0,.82f,side*1.25f),.075f,jade);
                spar(crown(-.17f,.64f,reelV),crown(.17f,.64f,reelV),.585f,.585f,saltBone);
                for(float face:{-1.f,1.f}){
                    const auto axle=[&](float u){return crown(face*u,.64f,reelV);};
                    spar(axle(.163f),axle(.213f),.507f,.497f,ink);
                    spar(axle(.21f),axle(.235f),.368f,.364f,seaGlass);
                    spar(axle(.232f),axle(.301f),.153f,.124f,brass);
                    for(int spoke=0;spoke<3;++spoke){
                        const float angle=2*PI*spoke/3.f;
                        const V radial{0,std::cos(angle),std::sin(angle)};
                        strut(axle(.247f)+radial*.181f,axle(.247f)+radial*.347f,.027f,glass,lamp);
                    }
                }
            }
            strut(crown(-.154f,.317f,-.39f),crown(-.154f,.317f,.39f),.045f,tar);
            for(int pulse=-3;pulse<=3;++pulse){
                const float z=pulse*.135f;
                strut(crown(-.122f,.04f,z),crown(-.122f,.116f+.043f*(3-std::abs(pulse)),z),
                      .029f,glass,lamp);
            }
        }else{
            // Open induction bow. The cross-braces stop above head height.
            // The return line hangs in two halves, with exposed copper tips.
            for(float side:{-1.f,1.f}){
                strut(crown(0,-1.05f,spanV*side),crown(0,.04f,(spanV-1.f)*side),.062f,aerialBand);
                strut(crown(0,.08f,spanV*side),crown(.25f,1.24f,2.34f*side),.083f,aerialCoat);
                strut(crown(.25f,1.24f,2.34f*side),crown(.12f,.54f,1.24f*side),.067f,brass);
                strut(crown(.12f,.54f,1.24f*side),crown(0,.04f,0),.072f,aerialCoat);
                for(int tine=0;tine<3;++tine){
                    const float t=.18f+.33f*tine;
                    const V foot=mix(crown(.12f,.54f,1.24f*side),crown(.25f,1.24f,2.34f*side),t);
                    const V tip=foot+V{.17f,.89f+.43f*tine,side*.18f};
                    strut(foot,tip,.043f,ivory);
                    spar(tip-up*.075f,tip+up*.099f,.079f,.059f,glass,lamp);
                }
                V cable=crown(0,-.026f,side*(spanV-.15f));
                for(int segment=1;segment<=6;++segment){
                    const float t=segment/6.f;
                    const V next=crown(.17f*t,-.026f-(side<0?1.09f:.73f)*t*t,
                                       side*mix(spanV-.15f,.34f,t));
                    strut(cable,next,.034f,tar);
                    cable=next;
                }
                const V tail=cable+V{0,-.093f,-side*.087f};
                spar(cable,tail,.059f,.05f,aerialBand);
                spar(tail,tail+V{0,-.121f,-side*.055f},.028f,.014f,brass);
            }
            spar(crown(0,0,0),crown(.32f,2.61f,0),.13f,.066f,aerialCoat);
            spar(crown(.315f,2.55f,0),crown(.372f,2.99f,0),.103f,.038f,glass,lamp);
            for(int strip=-3;strip<=3;++strip){
                const float z=strip*.225f,x=.84f-.134f*std::abs(strip);
                for(int cell=-2;cell<2;++cell){
                    const float l=x*cell*.5f,h=x*(cell+1)*.5f;
                    out.quad(onBank(l,z-.039f,.027f),onBank(l,z+.039f,.027f),
                             onBank(h,z+.039f,.027f),onBank(h,z-.039f,.027f),glass,lamp);
                }
            }
        }
    }
    return out;
}

struct ShoreStopCel{int frame;float height;};
inline ShoreStopCel shoreStopCel(const Stop& stop){
    switch(stop.kind){
    case Kind::Beacon:return {3,6.6f};
    case Kind::Archive:return stop.index==3?ShoreStopCel{3,6.6f}:ShoreStopCel{4,6.05f};
    case Kind::Echo:
        if(stop.index==2)return {6,2.3f};
        return {stop.index==3?5:4,6.05f};
    case Kind::Ruin:return {stop.index==0?5:4,6.05f};
    case Kind::Arena:return {5,4.6f};
    case Kind::DawnFerry:case Kind::Course:case Kind::Reply:case Kind::Vault:return {4,4.6f};
    default:return {-1,0};
    }
}
inline bool isShipServiceConsole(Kind kind){
    switch(kind){
    case Kind::Archive:case Kind::Mainframe:case Kind::Order:
    case Kind::Reactor:case Kind::ShipOrder:case Kind::Workshop:return true;
    default:return false;
    }
}
inline float shipServiceConsoleScale(Kind kind){
    return kind==Kind::Reactor||kind==Kind::Mainframe?1.2f:1.f;
}
inline unsigned shipServiceConsoleOcclusion(V eye,V body,V station,Kind kind){
    const float scale=shipServiceConsoleScale(kind);
    const V origin=(eye-station)*(1.f/scale);
    const auto blocked=[&](V point){
        const V ray=(point-eye)*(1.f/scale);
        const auto hit=[&](V low,V high){
            float enter=.012f,leave=.985f;
            const auto clip=[&](float start,float delta,float a,float b){
                if(std::abs(delta)<.0001f)return start>=a&&start<=b;
                const float first=(a-start)/delta,last=(b-start)/delta;
                enter=std::max(enter,std::min(first,last));
                leave=std::min(leave,std::max(first,last));
                return enter<=leave;
            };
            return clip(origin.x,ray.x,low.x,high.x)&&clip(origin.y,ray.y,low.y,high.y)&&
                   clip(origin.z,ray.z,low.z,high.z);
        };
        // Outer deck, raised display, and both support legs.
        return hit({-.89f,.62f,-.52f},{.89f,.92f,.49f})||
               hit({-.69f,.81f,.045f},{.69f,1.27f,.40f})||
               hit({-.83f,0.f,-.475f},{-.40f,.69f,.45f})||
               hit({.40f,0.f,-.475f},{.83f,.69f,.45f});
    };
    const V side=unit(V{eye.z-body.z,0,body.x-eye.x});
    unsigned count=0;
    for(float rise:{.47f,.96f,1.47f})count+=blocked(body+V{0,rise,0});
    for(float edge:{-.26f,.26f})count+=blocked(body+V{0,.73f,0}+side*edge);
    return count;
}
inline void appendShipServiceConsole(Mesh& mesh,V anchor,Kind kind,V signal){
    const float scale=shipServiceConsoleScale(kind);
    const bool powerStation=kind==Kind::Reactor,orderStation=kind==Kind::Order;
    const float stationLens=powerStation?19.f:orderStation?20.f:2.f;
    const V stationLight=powerStation?rgb(97,183,164):signal;
    const V stationCopper=rgb(176,127,76),stationSeal=rgb(22,34,43);
    const V steel=rgb(96,126,148),base=rgb(37,56,75);
    const V edge=rgb(121,153,164),panel=rgb(28,50,64),ceramic=rgb(62,81,104);
    const auto p=[&](float x,float y,float z){
        return anchor+V{x*scale,y*scale,z*scale};
    };
    const auto slab=[&](float x0,float x1,float z0,float z1,float low,float high,V top,V sides){
        shipDeckSlab(mesh,p(x0,high,z0),p(x0,high,z1),p(x1,high,z1),p(x1,high,z0),
                     (high-low)*scale,top,sides);
    };
    for(float side:{-1.f,1.f}){
        slab(side*.68f-.12f,side*.68f+.12f,-.45f,.42f,
             powerStation||orderStation?-.012f:.015f,.11f,edge,base);
        slab(side*.57f-.16f,side*.57f+.16f,-.35f,.33f,.09f,.66f,steel,base);
        slab(side*.63f-.056f,side*.63f+.056f,-.36f,.33f,.11f,.64f,edge,ceramic);
    }
    slab(-.64f,.64f,-.33f,.30f,.30f,.68f,ceramic,base);
    slab(-.86f,.86f,-.49f,.46f,.64f,.82f,steel,base);
    slab(-.82f,.82f,-.47f,.42f,.77f,.85f,edge,steel);
    slab(-.73f,.73f,-.39f,-.044f,.845f,.87f,panel,base);
    if(orderStation){
        // A sealed graphite cartridge in a bronze cradle, held down at
        // both ends. The split clasp repeats the shape of the floor lights.
        slab(-.665f,.378f,-.365f,-.066f,.866f,.881f,stationCopper,base);
        slab(-.611f,.321f,-.347f,-.083f,.876f,.909f,stationSeal,panel);
        for(float clasp:{-.505f,.218f}){
            slab(clasp-.029f,clasp+.029f,-.36f,-.072f,.879f,.918f,stationCopper,steel);
            slab(clasp-.045f,clasp+.045f,-.38f,-.329f,.873f,.915f,edge,base);
        }
        for(float notch:{-.345f,-.197f,-.049f}){
            mesh.quad(p(notch,.912f,-.272f),p(notch,.912f,-.163f),
                      p(notch+.072f,.912f,-.163f),p(notch+.072f,.912f,-.272f),stationLight,stationLens);
        }
    }else{
        for(int line=0;line<4;line++){
            const float z=-.32f+line*.069f;
            slab(-.59f,.35f,z,z+.030f,.867f,.885f,ceramic,steel);
        }
    }
    slab(.45f,.68f,-.33f,-.09f,.87f,.90f,orderStation?stationCopper:signal,ceramic);
    slab(-.66f,.66f,.075f,.37f,.84f,1.24f,orderStation?panel:ceramic,orderStation?stationSeal:steel);
    mesh.quad(p(-.57f,.92f,.071f),p(.57f,.92f,.071f),p(.57f,1.183f,.071f),p(-.57f,1.183f,.071f),panel);
    if(powerStation){
        // Three bevelled current meters sit inside the existing display
        // envelope. The two breaks in each light ring expose the dark well.
        for(float meterX:{-.36f,0.f,.36f}){
            const auto meterPoint=[&](int k,float radius,float depth){
                const float meterAngle=PI*.166666667f*float(k%12);
                return p(meterX+radius*std::cos(meterAngle),1.052f+radius*std::sin(meterAngle),depth);
            };
            for(int meterK=0;meterK<12;++meterK){
                mesh.quad(meterPoint(meterK,.124f,.072f),meterPoint(meterK,.097f,.047f),
                          meterPoint(meterK+1,.097f,.047f),meterPoint(meterK+1,.124f,.072f),stationCopper);
                if(meterK%6!=4)
                    mesh.quad(meterPoint(meterK,.097f,.047f),meterPoint(meterK,.069f,.058f),
                              meterPoint(meterK+1,.069f,.058f),meterPoint(meterK+1,.097f,.047f),
                              stationLight,stationLens);
            }
        }
    }else if(orderStation){
        // Recessed signature slot and a row of pinned safety catches.
        slab(-.56f,.56f,.05f,.083f,1.108f,1.156f,edge,stationCopper);
        slab(-.56f,.56f,.05f,.083f,.948f,.993f,steel,stationCopper);
        for(float jaw:{-.52f,.52f})
            slab(jaw-.031f,jaw+.031f,.046f,.082f,.979f,1.125f,stationCopper,steel);
        for(int pulseIndex=0;pulseIndex<7;++pulseIndex){
            const float sx=-.42f+.126f*pulseIndex;
            const float sy=1.029f+.012f*float(pulseIndex%3);
            mesh.quad(p(sx,sy,.067f),p(sx,1.087f,.067f),p(sx+.081f,1.087f,.067f),
                      p(sx+.081f,sy,.067f),stationLight,stationLens);
        }
    }else{
        for(int column=0;column<3;column++){
            const float x=-.45f+column*.34f;
            mesh.quad(p(x,.984f,.068f),p(x+.22f,.984f,.068f),p(x+.22f,1.027f,.068f),
                      p(x,1.027f,.068f),signal,2);
        }
    }
    mesh.quad(p(-.58f,.92f,.374f),p(.58f,.92f,.374f),p(.58f,1.16f,.374f),p(-.58f,1.16f,.374f),base);
    mesh.quad(p(-.46f,1.015f,.377f),p(.46f,1.015f,.377f),p(.46f,1.051f,.377f),p(-.46f,1.051f,.377f),
              stationLight,stationLens);
    if(powerStation||orderStation){
        // The front lamps remain visible at deck height while approaching
        // from the port aisle. Keep all housings behind the existing lip.
        for(float lug:{-.68f,.68f}){
            slab(lug-.115f,lug+.115f,-.512f,-.478f,.663f,.803f,stationCopper,stationSeal);
            mesh.quad(p(lug-.079f,.7f,-.515f),p(lug-.079f,.769f,-.515f),
                      p(lug+.079f,.769f,-.515f),p(lug+.079f,.7f,-.515f),stationLight,stationLens);
        }
    }
    if(powerStation){
        const V bronze=rgb(170,130,78);
        for(float side:{-1.f,1.f}){
            const float x=side*.735f;
            slab(x-.041f,x+.041f,-.405f,.36f,.853f,.905f,bronze,base);
            for(float z:{-.36f,.315f})
                slab(x-.026f,x+.026f,z-.028f,z+.028f,.905f,.918f,edge,steel);
        }
        slab(-.615f,-.42f,-.388f,-.337f,.872f,.904f,signal,ceramic);
        slab(.285f,.39f,-.388f,-.337f,.872f,.896f,bronze,ceramic);
    }
}

struct ShoreRadioHousing{
    V at,forward;
    float height,halfWidth;
    V operator()(float x,float y,float z) const{
        return at+V{forward.z,0,-forward.x}*x+forward*z+V{0,y,0};
    }
};
inline ShoreRadioHousing shoreRadioHousing(const Stop& stop){
    constexpr V bearings[]{{.378f,0,-.926f},{.583f,0,-.813f},{-.708f,0,-.706f},{.934f,0,-.357f}};
    return {{stop.x,surface(stop.x,stop.z),stop.z},unit(bearings[stop.index]),
        stop.index==3?1.83f:stop.index==0?2.54f:3.73f,stop.index==3?.77f:.62f};
}
inline Mesh makeShoreRadio(const Stop& stop){
    const auto p=shoreRadioHousing(stop);
    Mesh mesh;
    const float half=p.halfWidth,top=p.height;
    const V steel=rgb(145,160,154),casework=rgb(91,120,126),ink=rgb(48,67,74);
    const V brass=rgb(175,151,101),ceramic=rgb(195,186,149),glass=rgb(49,85,81);
    const auto box=[&](float a,float b,float c,float d,float low,float high,V cap,V shade){
        shipDeckSlab(mesh,p(a,high,c),p(a,high,d),p(b,high,d),p(b,high,c),high-low,cap,shade);
    };
    if(stop.index==0){
        const auto& bed=shoreSurfaceGrid();
        const auto foot=[&](float x,float z,float lift=.043f){
            const V at=p(x,0,z);
            return V{at.x,bed.height(at.x,at.z)+lift,at.z};
        };
        for(float side:{-1.f,1.f}){
            // Sink the full width of the shoe into the actual slope, including
            // the outside edges, before the bent leg and collar meet it.
            const float root=side*.44f;
            float shoe=.029f;
            for(float u:{root-.23f,root+.23f})for(float v:{-.92f,-.30f})
                shoe=std::min(shoe,foot(u,v,-.145f).y-p.at.y);
            box(root-.23f,root+.23f,-.92f,-.30f,std::min(shoe,-.27f),.101f,ceramic,ink);
            const float leg=side*.559f;
            float buried=shoe;
            for(float u:{leg-.112f,leg+.112f})for(float v:{-.919f,-.38f})
                buried=std::min(buried,foot(u,v,-.16f).y-p.at.y);
            box(leg-.108f,leg+.108f,-.913f,-.383f,buried,.174f,casework,ink);
            box(leg-.115f,leg+.115f,-.921f,-.375f,.167f,.214f,brass,casework);
            box(side*.44f-.16f,side*.44f+.16f,-.79f,-.41f,.086f,.154f,steel,ink);
            for(float z:{-.68f,-.44f})
                box(side*.44f-.056f,side*.44f+.056f,z-.052f,z+.052f,.148f,.182f,brass,ink);
            box(side*.23f-.032f,side*.23f+.032f,-.58f,-.43f,.23f,.83f,ink,casework);
            box(side*.23f-.033f,side*.23f+.033f,-.46f,-.32f,.29f,.36f,brass,casework);
        }
        for(int i=0;i<5;++i){
            const float xx=-.252f+static_cast<float>(i)*.086f;
            mesh.quad(p(xx,.854f,.344f),p(xx+.026f,.854f,.344f),
                      p(xx+.026f,.885f,.292f),p(xx,.885f,.292f),
                      i<3?rgb(104,180,165):rgb(155,125,73),i<3?2.f:0.f);
        }
        mesh.quad(foot(-.49f,2.07f,.057f),foot(-.49f,2.13f,.057f),
                  foot(.49f,2.13f,.057f),foot(.49f,2.07f,.057f),brass,6.f);
    }
    for(float x:{-half+.11f,half-.11f}){
        for(float z:{-.36f,.35f}){
            const V foot=p(x,0,z);
            float ground=terrain(foot.x,foot.z)-p.at.y-.11f;
            if(stop.index==0||stop.index==3){
                const auto& bed=shoreSurfaceGrid();
                ground=.025f;
                for(float u:{x-.112f,x+.112f})for(float v:{z-.13f,z+.13f}){
                    const V heel=p(u,0.f,v);
                    ground=std::min(ground,bed.height(heel.x,heel.z)-p.at.y-.115f);
                }
            }
            box(x-.112f,x+.112f,z-.13f,z+.13f,std::min(ground,.025f),.22f,steel,ink);
        }
    }
    box(-half,half,-.46f,.45f,.18f,.36f,steel,ink);
    box(-half+.08f,half-.08f,-.39f,.39f,.34f,.72f,casework,ink);
    for(float x:{-half+.048f,half-.048f})
        box(x-.038f,x+.038f,-.40f,.415f,.31f,.73f,ceramic,steel);
    box(-half+.066f,half-.066f,-.36f,.43f,.70f,.80f,steel,ink);
    mesh.quad(p(-half+.15f,.803f,.42f),p(half-.15f,.803f,.42f),
        p(half-.15f,1.03f,.045f),p(-half+.15f,1.03f,.045f),glass);
    mesh.quad(p(-half+.15f,1.03f,.045f),p(half-.15f,1.03f,.045f),
        p(half-.15f,.80f,-.30f),p(-half+.15f,.80f,-.30f),steel);
    for(float level:{.455f,.503f,.551f})
        mesh.quad(p(-half+.211f,level,.397f),p(half-.211f,level,.397f),
            p(half-.211f,level+.019f,.397f),p(-half+.211f,level+.019f,.397f),ink*.83f);
    for(float side:{-1.f,1.f}){
        const float panel=side*(half+.005f);
        mesh.quad(p(panel,.45f,-.17f),p(panel,.45f,.18f),p(panel,.61f,.18f),p(panel,.61f,-.17f),casework*.79f);
        for(float z:{-.132f,-.029f,.075f})
            mesh.quad(p(panel+side*.004f,.477f,z),p(panel+side*.004f,.477f,z+.043f),
                p(panel+side*.004f,.567f,z+.043f),p(panel+side*.004f,.567f,z),brass);
    }
    box(-.153f,.153f,-.405f,-.148f,.80f,1.12f,steel,casework);
    box(-.092f,.092f,-.358f,-.165f,1.05f,top-.05f,steel,ink);
    for(float y:{1.21f,top-.46f})
        box(-.12f,.12f,-.375f,-.151f,y-.047f,y+.047f,brass,casework);
    if(stop.index==3){
        // The quarter-inch records and folded watch sheet live on the desk,
        // not in the player's lane. The recording status lamps stay clear.
        const V nickel=rgb(135,144,138),paper=rgb(214,201,164),wax=rgb(123,103,81);
        box(.258f,.585f,.176f,.346f,.833f,.966f,brass,ink);
        box(.298f,.545f,.190f,.325f,.966f,.988f,casework,wax);
        for(float x:{.345f,.499f}){
            auto disc=[&](float a,float r,float h){
                return p(x+std::cos(a)*r,h,.257f+std::sin(a)*r);
            };
            for(int k=0;k<12;++k){
                const float a=k*(PI/6.f),b=(k+1)*(PI/6.f);
                mesh.quad(disc(a,.062f,.987f),disc(a,.062f,1.006f),
                          disc(b,.062f,1.006f),disc(b,.062f,.987f),wax);
                mesh.quad(disc(a,.062f,1.006f),disc(b,.062f,1.006f),
                          disc(b,.029f,1.008f),disc(a,.029f,1.008f),nickel);
                mesh.tri(disc(a,.029f,1.008f),disc(b,.029f,1.008f),disc(0,0,1.008f),ink);
            }
        }
        const auto sheet=[&](float x,float z,float layer){
            return p(x,.80f+(z+.30f)*(.23f/.345f)+layer,z);
        };
        mesh.quad(sheet(-.54f,-.254f,.012f),sheet(-.513f,-.053f,.012f),
                  sheet(-.255f,-.073f,.012f),sheet(-.278f,-.267f,.012f),paper);
        for(int line=0;line<4;++line){
            const float z=-.228f+line*.035f;
            mesh.quad(sheet(-.502f,z,.016f),sheet(-.496f,z+.012f,.016f),
                sheet(line==3?-.401f:-.322f,z+.011f,.016f),
                sheet(line==3?-.403f:-.325f,z,.016f),wax);
        }
    }
    const bool repeater=stop.index==1||stop.index==2;
    if(repeater){
        box(-.128f,.128f,-.395f,-.127f,1.72f,1.83f,casework,ink);
        box(-.12f,.12f,-.384f,-.138f,2.38f,2.48f,brass,casework);
        box(-.031f,.031f,-.446f,-.360f,1.36f,top-.47f,ink,casework);
    }
    for(float side:{-1.f,1.f}){
        const auto beam=[&](float a,float ay,float b,float by,V color,float halfDepth){
            const float d=std::hypot(b-a,by-ay);
            const float dx=(ay-by)*.041f/d,dy=(b-a)*.041f/d;
            const V aa=p(a+dx,ay+dy,-.265f-halfDepth),bb=p(b+dx,by+dy,-.265f-halfDepth);
            const V cc=p(b-dx,by-dy,-.265f-halfDepth),dd=p(a-dx,ay-dy,-.265f-halfDepth);
            const V forward=p.forward*(2.f*halfDepth);
            mesh.quad(aa,bb,cc,dd,color);
            mesh.quad(dd+forward,cc+forward,bb+forward,aa+forward,color);
            mesh.quad(aa,aa+forward,bb+forward,bb,steel);
            mesh.quad(bb,bb+forward,cc+forward,cc,ink);
            mesh.quad(cc,cc+forward,dd+forward,dd,casework);
            mesh.quad(dd,dd+forward,aa+forward,aa,casework);
        };
        const float tip=side*(stop.index==3?.31f:repeater?.66f:.54f);
        beam(side*.02f,top-.43f,tip,top-.13f,casework,.043f);
        box(tip-.068f,tip+.068f,-.32f,-.199f,top-.145f,top-.055f,ceramic,ink);
        if(repeater)
            box(tip-.085f,tip+.085f,-.339f,-.181f,top-.095f,top+.027f,brass,ink);
        if(stop.index==1){
            // West slope: two hollow bronze bells hanging from the fork.
            // The return inside the lip keeps the mouth dark from below.
            const float bellCentre=side*.553f;
            const V bellBronze=rgb(180,111,58),bellPatina=rgb(49,111,111);
            box(bellCentre-.043f,bellCentre+.043f,-.313f,-.217f,top-.34f,top-.137f,brass,ink);
            const auto bellPoint=[&](int i,float bellRadius,float bellDrop){
                const float bellAngle=PI*.2f*float(i%10);
                return p(bellCentre+bellRadius*std::cos(bellAngle),top-bellDrop,-.265f+bellRadius*std::sin(bellAngle));
            };
            const auto bellSkirt=[&](float bellUpper,float bellLower,float bellRim0,float bellRim1,V bellPaint){
                for(int i=0;i<10;++i)
                    mesh.quad(bellPoint(i,bellRim1,bellLower),bellPoint(i,bellRim0,bellUpper),
                              bellPoint(i+1,bellRim0,bellUpper),bellPoint(i+1,bellRim1,bellLower),bellPaint);
            };
            bellSkirt(.278f,.359f,.012f,.119f,brass);
            bellSkirt(.359f,.552f,.119f,.143f,bellPatina);
            bellSkirt(.552f,.638f,.143f,.191f,bellBronze);
            bellSkirt(.638f,.684f,.191f,.191f,brass);
            bellSkirt(.684f,.684f,.191f,.155f,bellBronze);
            bellSkirt(.684f,.476f,.155f,.092f,ink);
            bellSkirt(.476f,.476f,.092f,0.f,ink);
            box(bellCentre-.018f,bellCentre+.018f,-.283f,-.247f,top-.738f,top-.454f,steel,ink);
            box(bellCentre-.055f,bellCentre+.055f,-.32f,-.21f,top-.81f,top-.719f,brass,bellBronze);
        }else if(stop.index==2){
            // Salt ridge: paired banks of graduated porcelain chimes.
            // A straight yoke and staggered shoes read as a stepped comb.
            const V chimeEnamel=rgb(219,213,182),chimeCobalt=rgb(65,79,119);
            box(side*.485f-.258f,side*.485f+.258f,-.356f,-.174f,
                top-.363f,top-.281f,steel,chimeCobalt);
            box(side*.66f-.036f,side*.66f+.036f,-.305f,-.225f,
                top-.292f,top-.116f,brass,ink);
            for(int chime=0;chime<3;++chime){
                const float chimeX=side*(.31f+.177f*chime),chimeBottom=top-.69f-.215f*chime;
                box(chimeX-.027f,chimeX+.027f,-.294f,-.236f,top-.448f,top-.35f,brass,ink);
                box(chimeX-.055f,chimeX+.055f,-.327f,-.203f,chimeBottom,top-.427f,chimeEnamel,chimeEnamel);
                box(chimeX-.065f,chimeX+.065f,-.338f,-.192f,chimeBottom-.072f,chimeBottom+.027f,brass,chimeCobalt);
            }
        }
    }
    box(-.138f,.138f,-.404f,-.124f,top-.235f,top-.052f,brass,ink);
    box(-.11f,.11f,-.372f,-.16f,top-.10f,top,ceramic,casework);

    if(stop.index==0){
        const V oxidized=rgb(66,122,115),rib=rgb(177,186,148),brace=rgb(100,144,132);
        const V receiver=rgb(112,241,209);
        const auto drift=[](float y){return -.026f*y*y;};
        const auto rail=[&](float x,float y,float z){return p(x+drift(y),y,z);};
        const auto rectangularBeam=[&](float x,float y,float toX,float toY,float z,float width,V color){
            const float span=std::hypot(toX-x,toY-y);
            const float dx=(toY-y)*width/span,dy=(x-toX)*width/span;
            const float halfDepth=width*.68f;
            const V a=rail(x+dx,y+dy,z-halfDepth),b=rail(toX+dx,toY+dy,z-halfDepth);
            const V c=rail(toX-dx,toY-dy,z-halfDepth),d=rail(x-dx,y-dy,z-halfDepth);
            const V q=p.forward*(2.f*halfDepth);
            mesh.quad(a,b,c,d,color*.85f,130);
            mesh.quad(d+q,c+q,b+q,a+q,color,130);
            mesh.quad(a,a+q,b+q,b,color*.75f,130);
            mesh.quad(c,c+q,d+q,d,color*.62f,130);
            mesh.quad(b,b+q,c+q,c,rib,130);
            mesh.quad(d,d+q,a+q,a,oxidized,130);
        };
        constexpr std::array<float,5> height{-.22f,2.60f,4.70f,6.72f,8.41f};
        constexpr std::array<float,5> spread{.58f,.49f,.40f,.28f,.17f};
        for(size_t panel=0;panel+1<height.size();++panel){
            const float y=height[panel],topY=height[panel+1],root=spread[panel],tip=spread[panel+1];
            for(float side:{-1.f,1.f}){
                rectangularBeam(side*root,y,side*tip,topY,-.47f,.080f,rib);
                rectangularBeam(side*root,y,side*tip,topY,-.82f,.071f,oxidized);
                mesh.quad(rail(side*root-.059f,y,-.46f),rail(side*root-.059f,y,-.82f),
                          rail(side*tip-.055f,topY,-.82f),rail(side*tip-.055f,topY,-.46f),brace);
            }
            rectangularBeam(-root,y,tip,topY,-.48f,.032f,brace);
            rectangularBeam(root,y,-tip,topY,-.82f,.037f,oxidized);
            rectangularBeam(-tip,topY,tip,topY,-.45f,.057f,rib);
            rectangularBeam(-tip,topY,tip,topY,-.84f,.051f,brace);
            for(float side:{-1.f,1.f}){
                const float pin=side*tip+drift(topY);
                box(pin-.063f,pin+.063f,-.911f,-.382f,topY-.057f,topY+.057f,brass,casework);
            }
        }
        constexpr std::array<float,8> outlineX{0.f,.62f,1.18f,.67f,0.f,-.67f,-1.18f,-.62f};
        constexpr std::array<float,8> outlineY{1.00f,.78f,.12f,-.55f,-.75f,-.55f,.12f,.78f};
        constexpr float crown=8.57f;
        const float reach=drift(crown);
        const auto collector=[&](float z,V metal){
            for(size_t k=0;k<outlineX.size();++k){
                const size_t n=(k+1)%outlineX.size();
                mesh.quad(p(reach+outlineX[k],crown+outlineY[k],z),
                          p(reach+outlineX[n],crown+outlineY[n],z),
                          p(reach+outlineX[n]*.80f,crown+outlineY[n]*.76f,z),
                          p(reach+outlineX[k]*.80f,crown+outlineY[k]*.76f,z),metal);
            }
        };
        collector(-.44f,rib);collector(-.86f,oxidized);
        // Close the collector's edge and its inner reveal. The brass separators
        // are solid, with two independently fed arcs recessed into the opening.
        const auto ringAt=[&](size_t j,float z,bool inner){
            return p(reach+outlineX[j]*(inner?.80f:1.f),crown+outlineY[j]*(inner?.76f:1.f),z);
        };
        for(size_t k=0;k<outlineX.size();++k){
            const size_t n=(k+1)%outlineX.size();
            mesh.quad(ringAt(k,-.86f,false),ringAt(n,-.86f,false),ringAt(n,-.44f,false),ringAt(k,-.44f,false),brace,130);
            mesh.quad(ringAt(k,-.44f,true),ringAt(n,-.44f,true),ringAt(n,-.86f,true),ringAt(k,-.86f,true),ink,130);
            const float band=k<4?1.f:2.f;
            for(float z:{-.433f,-.867f}){
                const auto enamel=[&](float along,float across){
                    const V a=mix(ringAt(k,z,true),ringAt(k,z,false),across);
                    const V b=mix(ringAt(n,z,true),ringAt(n,z,false),across);
                    return mix(a,b,along);
                };
                arrivalInset(mesh,enamel(.06f,.24f),enamel(.94f,.24f),enamel(.94f,.51f),enamel(.06f,.51f),
                             band<1.5f?rgb(255,194,106):rgb(137,213,255),130.f,band);
            }
        }
        // Two smaller readouts at eye level repeat the west/east state from
        // both sides. They sit in the mast cage rather than in the walking lane.
        for(float side:{-1.f,1.f}){
            const float cy=1.63f,x0=drift(cy)+side*.288f;
            for(float face:{-1.f,1.f}){
                const auto lens=[&](float a,float r,float depth){
                    return p(x0+r*std::cos(a),cy+r*std::sin(a),-.65f+face*depth);
                };
                for(int j=0;j<16;++j){
                    const float a=j*(PI/8.f),b=(j+1)*(PI/8.f);
                    mesh.quad(lens(a,.183f,0),lens(b,.183f,0),lens(b,.183f,.241f),lens(a,.183f,.241f),ink,130);
                    mesh.quad(lens(a,.183f,.241f),lens(b,.183f,.241f),lens(b,.118f,.266f),lens(a,.118f,.266f),brass,130);
                    mesh.tri(lens(a,.118f,.266f),lens(b,.118f,.266f),lens(0,0,.272f),glass,130);
                    arrivalInset(mesh,lens(a,.094f,.273f),lens(b,.094f,.273f),lens(b,.047f,.282f),lens(a,.047f,.282f),
                        side>0?rgb(255,194,106):rgb(137,213,255),130.f,side>0?1.f:2.f);
                }
            }
            box(x0-.054f,x0+.054f,-.734f,-.57f,1.09f,1.48f,steel,ink);
        }
        box(-.523f,.493f,-.742f,-.561f,1.054f,1.134f,brass,casework);
        box(reach-.11f,reach+.11f,-.85f,-.44f,7.83f,9.43f,steel,ink);
        for(float z:{-.417f,-.885f}){
            mesh.quad(p(reach-.91f,8.59f,z),p(reach,8.39f,z),
                      p(reach+.91f,8.59f,z),p(reach,8.79f,z),receiver,2.f);
        }
        box(reach-.115f,reach+.115f,-.88f,-.42f,9.46f,9.66f,ceramic,oxidized);
    }
    return mesh;
}
inline void appendShoreRadioLights(Mesh& mesh,const Stop& stop,V color,float phase,bool receiving,bool publicRelay,bool locked=false){
    const auto p=shoreRadioHousing(stop);
    const float y=p.height-.144f;
    const bool relayTower=stop.index==1||stop.index==2;
    const bool relayReady=receiving&&phase>=ShoreRadioOpen&&phase<=ShoreRadioClose;
    // Index the entire closed interval continuously, including the wrap.
    const float relaySweep=sat((phase+(phase<ShoreRadioOpen?1.f:0.f)-ShoreRadioClose)/
                          (1.f+ShoreRadioOpen-ShoreRadioClose));
    const float relayBeat=relayReady?(phase-ShoreRadioOpen)/(ShoreRadioClose-ShoreRadioOpen):0.f;
    const V relaySignal=color;
    if(receiving&&!locked){
        // A soft two-beat answer on the west slope, one stroke on the ridge.
        const float relayWave=std::sin(PI*(stop.index==1?2.f:1.f)*(relayReady?relayBeat:relaySweep));
        color=color*((relayReady?.79f:.46f)+(relayReady?.21f:.32f)*relayWave*relayWave);
    }
    const auto lamp=[&](float x0,float x1,float a,float b,float z,V tint){
        mesh.quad(p(x0,a,z),p(x1,a,z),p(x1,b,z),p(x0,b,z),tint,2);
    };
    lamp(-.082f,.082f,y-.034f,y+.037f,-.121f,color);
    lamp(-.082f,.082f,y-.034f,y+.037f,-.407f,color*.77f);
    mesh.quad(p(.14f,y-.036f,-.34f),p(.14f,y-.036f,-.184f),
        p(.14f,y+.039f,-.184f),p(.14f,y+.039f,-.34f),color*.83f,2);
    mesh.quad(p(-.14f,y+.039f,-.34f),p(-.14f,y+.039f,-.184f),
        p(-.14f,y-.036f,-.184f),p(-.14f,y-.036f,-.34f),color*.83f,2);
    if(relayTower){
        for(float x:{-.66f,.66f}){
            const float low=p.height-.054f,high=p.height-.005f;
            lamp(x-.067f,x+.067f,low,high,-.179f,color*.96f);
            lamp(x-.067f,x+.067f,low,high,-.341f,color*.83f);
            for(float side:{-1.f,1.f}){
                const float end=x+side*.087f;
                mesh.quad(p(end,low,-.322f),p(end,low,-.198f),
                    p(end,high,-.198f),p(end,high,-.322f),color*.86f,2);
            }
        }
        // The same four-sided mast carries all states. One rising tick while
        // waiting, three gold bands in the capture window, a solid gold sleeve
        // while held and a steady mint band after recording.
        const auto relayBand=[&](float low,float high,V tint){
            lamp(-.094f,.094f,low,high,-.161f,tint);
            lamp(-.094f,.094f,low,high,-.362f,tint*.85f);
            for(float edge:{-.095f,.095f})
                mesh.quad(p(edge,low,-.36f),p(edge,low,-.163f),
                          p(edge,high,-.163f),p(edge,high,-.36f),tint*.90f,2);
        };
        if(!receiving)relayBand(2.682f,2.844f,relaySignal*.86f);
        else if(locked)relayBand(2.536f,2.982f,relaySignal*.91f);
        else if(relayReady){
            for(float low:{2.54f,2.713f,2.886f})relayBand(low,low+.092f,color);
        }else{
            const float low=2.536f+.35f*smooth(relaySweep);
            relayBand(low,low+.09f,color);
        }
        if(locked){
            mesh.quad(p(-.239f,.867f,.32f),p(.239f,.867f,.32f),
                      p(.239f,.920f,.234f),p(-.239f,.920f,.234f),relaySignal*.92f,2);
            return;
        }
    }
    for(int tap=0;tap<3;tap++){
        const float x=(tap-1)*.175f;
        const float relayCursor=1.f-smooth(std::abs(float(tap)-2.f*relaySweep));
        const V glow=relayTower?color*(receiving&&!relayReady?.18f+.82f*relayCursor:.93f):
                           color*(publicRelay?.96f:.54f+tap*.12f);
        mesh.quad(p(x-.055f,.867f,.32f),p(x+.055f,.867f,.32f),
            p(x+.055f,.920f,.234f),p(x-.055f,.920f,.234f),glow,2);
    }
}
inline V tidePostAttendant(){
    const auto& stop=tideStops()[0];
    const float x=stop.x+2.7f,z=stop.z-.45f;
    return {x,surface(x,z),z};
}

// Vault pressure plates use the same triangular surface as the shore.
// The two rims, registration ticks and Roman numerals all participate in depth.
// Two-sided tidal clock. The signal attributes carry the plate number
// and the fractional time at which each enamel segment lights up.
// A stone apron built directly on the same triangulated shore as the player's
// soles. Grout, the inlaid meridian and both sockets remain after the seal opens.
inline void layClockCourt(Mesh& court){
    const auto& land=shoreSurfaceGrid();
    constexpr float originX=ClockGate::x,originZ=25.f;
    const V mortarTint=rgb(65,72,77),slate=rgb(107,125,129),sand=rgb(177,165,138);
    const V darkRim=rgb(49,71,77),metal=rgb(206,157,86),highlight=rgb(246,214,146);
    const auto ground=[&](float u,float v,float offset){
        const float px=originX+u,pz=originZ+v;
        return V{px,land.height(px,pz)+offset,pz};
    };
    const auto tile=[&](float west,float east,float back,float front,float level,V tint){
        court.quad(ground(west,back,level),ground(west,front,level),
                   ground(east,front,level),ground(east,back,level),tint);
    };
    // Each paver has a broken corner, a light-catching arris and a dark edge.
    // A double soldier course runs along the gate piers.
    for(int row=-4;row<9;++row){
        const float back=float(row)*.52f;
        const int extent=row==-4?5:row==-3?6:row==8?4:row==7?5:7;
        for(int col=-extent;col<extent;++col){
            const unsigned seed=unsigned((row+6)*391+(col+11)*47);
            const bool endTile=col==-extent||col==extent-1;
            // Keep dressed edge tiles under the same footprint used by footsteps.
            // Vary the corner wear instead of leaving a hole over a stone contact.
            const float left=float(col)*.64f;
            const float gap=.012f+rand01(seed+17u)*.009f;
            const float x0=left+gap,x1=left+.64f-gap;
            const float z0=back+gap,z1=back+.52f-gap;
            const float cut=.032f+rand01(seed+31u)*(endTile?.135f:.044f);
            const bool border=endTile||row==-4||row==8;
            const float variation=rand01(seed+65u);
            const V tint=border?mix(sand,slate,variation*.47f):
                mix(slate,sand,.14f+.46f*variation);
            const float rise=.022f+.004f*variation;
            for(int ix=0;ix<2;++ix)for(int iz=0;iz<2;++iz)
                tile(left+ix*.32f,left+(ix+1)*.32f,back+iz*.26f,back+(iz+1)*.26f,.011f,mortarTint);
            const V centre=ground((x0+x1)*.5f,(z0+z1)*.5f,rise);
            const std::array<V,8> rimPoints={{
                ground(x0,z0+cut,rise),ground(x0,z1-.034f,rise),ground(x0+.034f,z1,rise),
                ground(x1-cut*.5f,z1,rise),ground(x1,z1-cut*.5f,rise),ground(x1,z0+.038f,rise),
                ground(x1-.038f,z0,rise),ground(x0+cut,z0,rise)}};
            for(int corner=0;corner<8;++corner){
                const V p0=rimPoints[corner],p1=rimPoints[(corner+1)%8];
                court.tri(centre,p0,p1,tint,26);
                const V lip{0,.048f,0};
                court.quad(p0,p0-lip,p1-lip,p1,tint*.64f);
            }
            tile(x0+cut,x1-.04f,z0,z0+.023f,rise+.003f,tint*1.16f);
        }
    }
    // Recessed footing flanges, stepped into the hillside. No change to the
    // vertical collision faces or the walkable line through the opening.
    for(float side:{-1.f,1.f}){
        const float u=side*ClockGate::axis,v=ClockGate::z-originZ;
        for(int ix=-4;ix<4;++ix)for(int iz=-4;iz<4;++iz){
            const float x=u+ix*.202f,z=v+iz*.216f;
            const bool outer=ix==-4||ix==3||iz==-4||iz==3;
            const bool clip=(ix==-4||ix==3)&&(iz==-4||iz==3);
            if(!clip)tile(x,x+.202f,z,z+.216f,outer?.041f:.059f,outer?darkRim:sand);
        }
        for(float edgeSign:{-1.f,1.f}){
            for(int step=0;step<12;++step){
                const float z=v-.62f+float(step)*.104f;
                tile(u+edgeSign*.66f-.021f,u+edgeSign*.66f+.021f,z,z+.104f,.061f,metal);
            }
        }
        // Twin signal paths return to the central dial below the arch.
        for(int step=0;step<21;++step){
            const float z=1.37f+float(step)*.126f;
            const float x=side*1.52f;
            tile(x-.083f,x+.083f,z,z+.126f,.038f,darkRim);
            tile(x-.017f,x+.017f,z,z+.126f,.045f,metal);
            if(step%4==1)tile(x-.057f,x+.057f,z+.034f,z+.074f,.048f,highlight);
        }
    }
    const auto wheel=[&](float centreX,float centreZ,float rad,int segments,bool socket){
        const auto at=[&](float angle,float factor,float lift){
            return ground(centreX+rad*factor*std::cos(angle),centreZ+rad*factor*std::sin(angle),lift);
        };
        for(int k=0;k<segments;++k){
            const float start=2.f*PI*k/segments,finish=2.f*PI*(k+1)/segments;
            const auto band=[&](float inner,float outer,float level,V tint){
                court.quad(at(start,inner,level),at(finish,inner,level),at(finish,outer,level),at(start,outer,level),tint);
            };
            court.tri(ground(centreX,centreZ,.034f),at(finish,.17f,.034f),at(start,.17f,.034f),darkRim);
            for(int ring=1;ring<6;++ring){
                band(float(ring)/6.f,float(ring+1)/6.f,.034f,
                    ring==5?mortarTint:(socket?rgb(65,84,89):rgb(74,100,101)));
            }
            band(.958f,1.f,.043f,metal);
            band(.813f,.834f,.046f,metal);
            band(.46f,.476f,.042f,sand);
            if(k%3==0)band(.85f,k%9==0?.956f:.909f,.045f,k%9==0?highlight:sand);
            if(k%6!=5)band(.71f,.753f,.041f,socket?slate:metal);
            if(!socket&&k%2==0)band(.13f,.15f,.05f,highlight);
        }
        if(!socket)for(int ray=0;ray<8;++ray){
            const float theta=2.f*PI*ray/8.f,tip=ray%2?.48f:.695f;
            const V base=ground(centreX,centreZ,.051f),peak=at(theta,tip,.051f);
            court.tri(base,at(theta+.64f,.163f,.051f),peak,highlight);
            court.tri(base,peak,at(theta-.64f,.163f,.051f),metal);
        }
    };
    for(int k=0;k<2;++k){
        const V centre=vaultPlate(k);
        wheel(centre.x-originX,centre.z-originZ,1.53f,72,true);
        // A ceramic return channel takes each plate to its own pier.
        // The channel stays on the paving after the moving inserts settle.
        const float sourceX=centre.x-originX;
        const float pierX=(k?1.f:-1.f)*ClockGate::axis;
        const float pierZ=ClockGate::z-originZ-.57f;
        for(int joint=0;joint<5;++joint){
            const float t0=joint*.2f,t1=t0+.2f;
            const float ux=mix(sourceX,pierX,t0),vx=mix(sourceX,pierX,t1);
            const float uz=mix(1.347f,pierZ,t0),vz=mix(1.347f,pierZ,t1);
            const auto jointStrip=[&](float width,float lift,V paint,float mat){
                court.quad(ground(ux-width,uz,lift),ground(vx-width,vz,lift),
                           ground(vx+width,vz,lift),ground(ux+width,uz,lift),paint,mat);
            };
            jointStrip(.125f,.065f,darkRim,0.f);
            jointStrip(.088f,.071f,highlight,0.f);
            jointStrip(.051f,.077f,{float(k),.034f+.014f*joint,0},38.f);
        }
    }
    wheel(0.f,.02f,.94f,72,false);
}
// An open-sided letter counter. A weathered double roof and enamel mail seal
// are modelled on both sides so the landmark can be approached from the hills.
inline void layReplyShelter(Mesh& bank){
    using S=ReplyShelter;
    const V ink=rgb(33,51,65),teal=rgb(34,98,102),jade=rgb(77,143,135);
    const V oak=rgb(148,83,54),cedar=rgb(88,56,50),wax=rgb(189,65,46);
    const V metal=rgb(194,134,67),foil=rgb(247,204,121),page=rgb(248,233,190);
    const auto point=[](float u,float y,float v){return V{S::x-v,S::level()+y,S::z+u};};
    const auto box=[&](float u,float v,float bottom,float top,float rx,float rz,V tint,float mat=63.f){
        const V a=point(u-rx,bottom,v-rz),b=point(u+rx,bottom,v-rz);
        const V c=point(u+rx,bottom,v+rz),d=point(u-rx,bottom,v+rz),rise{0,top-bottom,0};
        bank.quad(a,a+rise,b+rise,b,tint,mat);
        bank.quad(b,b+rise,c+rise,c,tint*.85f,mat);
        bank.quad(c,c+rise,d+rise,d,tint*.93f,mat);
        bank.quad(d,d+rise,a+rise,a,tint*.76f,mat);
        bank.quad(a+rise,d+rise,c+rise,b+rise,tint*1.09f,mat);
        bank.quad(a,b,c,d,tint*.62f,mat);
    };
    const auto beam=[&](V from,V to,float half,V tint){
        const V along=unit(to-from);
        const V side=unit(cross(along,std::abs(along.y)>.85f?V{0,0,1}:V{0,1,0}))*half;
        const V up=unit(cross(along,side))*half;
        const std::array<V,4> ring={side+up,up-side,(up+side)*-1.f,side-up};
        for(int k=0;k<4;++k){
            const V p=ring[k],q=ring[(k+1)%4];
            bank.quad(from+p,from+q,to+q,to+p,tint,63.f);
        }
    };
    // Cast brass escutcheons and oval pulls have real thickness. All local
    // offsets are measured from the writing side, with +u along the drawer.
    const auto boss=[&](float u,float y,float v,float radius,V color){
        const auto ring=[&](int k,float scale,float depth){
            const float theta=2.f*PI*float(k%12)/12.f;
            return point(u+radius*scale*std::cos(theta),y+radius*scale*std::sin(theta),v-depth);
        };
        for(int k=0;k<12;++k){
            bank.quad(ring(k,1,0),ring(k+1,1,0),ring(k+1,.72f,.014f),ring(k,.72f,.014f),color,69.f);
            bank.tri(ring(k,.72f,.014f),ring(k+1,.72f,.014f),point(u,y,v-.022f),color*1.07f,69.f);
        }
    };
    const auto handle=[&](float u,float y){
        const auto loop=[&](int k,int section){
            const float theta=2.f*PI*float(k%16)/16.f;
            const float phi=2.f*PI*float(section%5)/5.f;
            const float lip=.014f*std::cos(phi);
            return point(u+(.115f+lip)*std::cos(theta),y+(.081f+lip)*std::sin(theta),
                         .092f+.014f*std::sin(phi)+.013f*std::sin(theta));
        };
        for(int k=0;k<16;++k)for(int j=0;j<5;++j)
            bank.quad(loop(k,j),loop(k,j+1),loop(k+1,j+1),loop(k+1,j),metal,69.f);
        for(float pin:{-.053f,.053f}){
            box(u+pin,.121f,y+.051f,y+.095f,.017f,.043f,metal,69.f);
            boss(u+pin,y+.073f,.079f,.022f,foil);
        }
    };
    // Keep the tiled floor level and bury the plinth below the lowest bank edge.
    const auto& bankLand=shoreSurfaceGrid();
    constexpr float baseU=3.18f,baseV=2.34f,baseCenter=-.08f;
    float baseBottom=-.68f;
    const auto sampleEdge=[&](float u,float v){
        const V at=point(u,0,v);
        baseBottom=std::min(baseBottom,bankLand.height(at.x,at.z)-at.y-.11f);
    };
    for(int i=0;i<=32;++i){
        const float t=float(i)/16.f-1.f;
        for(float side:{-1.f,1.f}){
            sampleEdge(t*baseU,baseCenter+side*baseV);
            sampleEdge(side*baseU,baseCenter+t*baseV);
        }
    }
    box(0,baseCenter,baseBottom,.019f,baseU,baseV,rgb(77,83,87),26);
    for(int i=0;i<10;++i)for(int j=0;j<7;++j){
        const float u=(i-4.5f)*.636f,v=(j-3.f)*.668f-.08f;
        const V tint=mix(rgb(108,116,119),rgb(197,183,158),rand01(unsigned(795+i*67+j*37))*.64f);
        box(u,v,.016f,.044f,.31f,.325f,tint,26);
    }
    for(float sign:{-1.f,1.f}){
        const float u=sign*2.25f;
        box(u,.89f,.042f,.32f,.255f,.255f,ink,26);
        box(u,.89f,.32f,.41f,.231f,.231f,metal);
        box(u,.89f,.41f,3.95f,.157f,.157f,cedar);
        box(u,.724f,.46f,3.64f,.101f,.016f,oak);
        for(float y:{.55f,2.96f,3.32f,3.76f})box(u,.89f,y,y+.061f,.184f,.184f,metal);
        beam(point(u,2.97f,.89f),point(sign*1.38f,3.81f,.89f),.087f,oak);
        for(float z:{-1.f,1.f})beam(point(u,3.08f,.89f),point(u,3.81f,.89f+z*1.23f),.084f,cedar);
        box(u,.58f,3.77f,3.93f,.134f,1.52f,oak);
    }
    box(0,.89f,3.63f,3.85f,2.98f,.137f,cedar);
    box(0,.74f,3.69f,3.74f,2.98f,.026f,metal);
    // Flared eaves with standing seams and turned-up brass edges.
    const auto roof=[&](float u,float t,float sign,float lift){
        const float q=std::abs(u)/3.05f;
        const float y=5.04f-1.54f*t+.39f*t*t+.345f*q*q*q*q;
        return point(u,y+lift,.60f+sign*t*1.75f);
    };
    for(float sign:{-1.f,1.f}){
        for(int col=0;col<24;++col){
            const float u=(col-12)*3.05f/12.f,n=u+3.05f/12.f;
            for(int row=0;row<6;++row){
                const float a=row/6.f,b=(row+1)/6.f;
                const V tint=mix(teal,jade,.18f+.37f*rand01(unsigned(col*19+row*47+56)));
                const auto panel=[&](float l,float h,float y,V color){
                    bank.quad(roof(l,a,sign,y),roof(l,b,sign,y),roof(h,b,sign,y),roof(h,a,sign,y),color,65.f);
                };
                panel(u,n,0,tint);
                panel(u,n,-.129f,cedar);
                panel(u,u+.022f,.015f,col%6?ink:metal);
                // Rolled tile ribs and overlapping glazed tile courses.
                beam(roof(u,a,sign,.019f),roof(u,b,sign,.019f),.018f,col%6?jade:foil);
                if(row>0){
                    bank.quad(roof(u,a,sign,.007f),roof(u,a+.016f,sign,.008f),
                              roof(n,a+.016f,sign,.008f),roof(n,a,sign,.007f),ink,65.f);
                }
                if(col==0||col==23){
                    const float edge=col==0?u:n;
                    bank.quad(roof(edge,a,sign,-.14f),roof(edge,b,sign,-.14f),
                              roof(edge,b,sign,.028f),roof(edge,a,sign,.028f),metal);
                }
            }
            for(int k=0;k<3;++k){
                const float lo=-.18f+.066f*k;
                bank.quad(roof(u,1,sign,lo),roof(n,1,sign,lo),roof(n,1,sign,lo+.066f),roof(u,1,sign,lo+.066f),
                          k==1?foil:ink);
            }
        }
        for(int k=0;k<12;++k)
            beam(roof(sign*3.05f*k/12.f,0,1,.047f),roof(sign*3.05f*(k+1)/12.f,0,1,.047f),.074f,metal);
    }
    // Enamel envelope sign, folded edges and a circular sealing stamp.
    box(0,-1.17f,3.43f,4.27f,.76f,.089f,metal);
    box(0,-1.27f,3.48f,4.22f,.705f,.024f,ink);
    box(0,-1.31f,3.61f,4.1f,.477f,.012f,page);
    for(float sign:{-1.f,1.f}){
        beam(point(sign*.46f,4.09f,-1.337f),point(0,3.8f,-1.337f),.021f,teal);
        beam(point(sign*.46f,3.63f,-1.337f),point(sign*.17f,3.864f,-1.337f),.014f,metal);
        box(sign*.597f,-1.31f,3.68f,4.f,.015f,.033f,foil);
    }
    for(int k=0;k<18;++k){
        const float a=2*PI*k/18.f,b=2*PI*(k+1)/18.f;
        bank.tri(point(0,3.82f,-1.371f),point(.084f*std::cos(b),3.82f+.084f*std::sin(b),-1.371f),
                 point(.084f*std::cos(a),3.82f+.084f*std::sin(a),-1.371f),wax);
    }
    boss(0,3.82f,-1.371f,.047f,foil);
    for(float sign:{-1.f,1.f}){
        // An open fan of bent ribs grows from each capital into the crossbeam.
        const float seat=sign*2.25f;
        for(int tier=0;tier<3;++tier){
            const float span=.47f+.173f*float(tier);
            V prevPoint=point(seat,3.60f-span,.664f);
            for(int k=1;k<=7;++k){
                const float theta=PI*.5f*float(k)/7.f;
                const V nextPoint=point(seat-sign*span*std::sin(theta),3.60f-span*std::cos(theta),.664f);
                beam(prevPoint,nextPoint,tier==2?.027f:.016f,tier==1?foil:teal);
                prevPoint=nextPoint;
            }
            beam(prevPoint,point(seat-sign*span,3.72f,.765f),.028f,metal);
        }
        for(int k=1;k<=3;++k){
            const float theta=PI*.125f*float(k);
            const auto rib=[&](float span){return point(seat-sign*span*std::sin(theta),3.60f-span*std::cos(theta),.664f);};
            beam(rib(.47f),rib(.816f),.015f,metal);
        }
        for(float y:{3.54f,4.155f})boss(sign*.643f,y,-1.296f,.034f,foil);
        for(int k=0;k<6;++k){
            const float u=sign*(.89f+.355f*float(k));
            const V centre=roof(u,1.f,-1.f,-.093f);
            boss(u,centre.y-S::level(),-1.16f,.057f,metal);
        }
    }
    // Slotted cabinet, brass pulls and correspondence laid on the writing ledge.
    box(0,.77f,.06f,1.39f,1.42f,.50f,cedar);
    box(0,.77f,.12f,.27f,1.49f,.54f,ink);
    box(0,.77f,1.37f,1.51f,1.51f,.57f,oak);
    box(0,.196f,1.397f,1.427f,1.5f,.015f,metal);
    for(int k=-1;k<=1;++k)for(int j=0;j<2;++j){
        const float low=.305f+j*.517f;
        box(k*.925f,.231f,low,low+.478f,.437f,.048f,k==0?teal:oak);
        box(k*.925f,.173f,low+.16f,low+.30f,.123f,.018f,metal);
        box(k*.925f,.15f,low+.196f,low+.26f,.084f,.013f,ink);
        handle(float(k)*.925f,low+.156f);
        for(float corner:{-.325f,.325f}){
            const float mid=float(k)*.925f+corner;
            boss(mid,low+.233f,.181f,.046f,metal);
            for(float end:{-1.f,1.f}){
                const V apex=point(mid,low+.233f+end*.126f,.173f);
                beam(point(mid-.052f,low+.233f,.173f),apex,.007f,metal);
                beam(point(mid+.052f,low+.233f,.173f),apex,.007f,metal);
            }
        }
    }
    box(0,1.015f,1.511f,2.14f,.73f,.207f,teal);
    box(0,1.015f,2.14f,2.199f,.777f,.234f,metal);
    box(0,.8f,1.737f,1.94f,.56f,.019f,foil);
    box(0,.768f,1.764f,1.895f,.501f,.016f,ink);
    for(int n=0;n<4;++n)box(-.668f+n*.051f,.51f,1.51f+n*.012f,1.52f+n*.012f,.377f,.213f,page);
    box(.66f,.532f,1.51f,1.53f,.413f,.227f,page);
    box(.66f,.532f,1.53f,1.535f,.041f,.227f,wax);
    // A capped ink well beside the ribboned packet, and a leaning feather.
    const auto lathe=[&](int k,float radius,float y){
        const float theta=2.f*PI*float(k%12)/12.f;
        return point(.053f+radius*std::cos(theta),y,.505f+radius*std::sin(theta));
    };
    constexpr float inkY[]={1.51f,1.537f,1.645f,1.681f,1.712f};
    constexpr float inkR[]={.108f,.119f,.111f,.066f,.074f};
    for(int k=0;k<12;++k){
        for(int band=0;band<4;++band){
            const auto stop=[&](int a,int b){return lathe(a,inkR[b],inkY[b]);};
            bank.quad(stop(k,band),stop(k+1,band),stop(k+1,band+1),stop(k,band+1),
                      band==0||band==3?metal:teal,band==0||band==3?69.f:65.f);
        }
        bank.tri(lathe(k,.074f,1.712f),lathe(k+1,.074f,1.712f),point(.053f,1.712f,.505f),ink,63.f);
    }
    const V nib=point(.053f,1.712f,.505f),quill=point(-.261f,2.212f,.57f);
    beam(nib,quill,.008f,foil);
    for(int k=0;k<9;++k){
        const float t=.19f+.083f*float(k);
        const V base=mix(nib,quill,t),end=mix(nib,quill,t+.085f);
        const float spread=.064f*std::sin(float(k+1)*PI/10.f);
        for(float flank:{-1.f,1.f}){
            const V wing{0,.54f*flank*spread,flank*spread};
            bank.quad(base,base+wing+(quill-nib)*.109f,end+wing+(quill-nib)*.076f,end,
                      flank>0?page:rgb(173,214,188),63.f);
        }
    }
    for(float side:{-1.f,1.f})for(float back:{-1.f,1.f})
        box(1.98f+.294f*side,-.45f+.246f*back,.04f,.77f,.055f,.055f,cedar);
    box(1.98f,-.45f,.74f,.85f,.413f,.371f,oak);
    box(1.98f,-.45f,.85f,.933f,.372f,.331f,teal);
    for(int sideIndex=0;sideIndex<2;++sideIndex){
        const float u=sideIndex?1.95f:-1.95f;
        box(u,-.86f,3.39f,3.972f,.021f,.021f,metal);
        for(float y:{2.45f,3.32f})box(u,-.86f,y,y+.093f,.262f,.242f,ink);
        box(u,-.86f,2.54f,3.32f,.214f,.192f,page,58.f+sideIndex);
        for(float t:{-.214f,0.f,.214f})box(u+t,-1.059f,2.54f,3.32f,.014f,.013f,metal);
        for(float y:{2.621f,3.201f})box(u,-.86f,y,y+.031f,.231f,.204f,metal);
        box(u,-.86f,2.12f,2.46f,.03f,.03f,wax);
        box(u,-.86f,2.367f,2.43f,.064f,.064f,foil);
    }
    // Two banks of shallow pigeonholes sit on the desk. Each packet rests
    // on an actual shelf with a dark back, folds, a paper band and a seal.
    for(float hand:{-1.f,1.f}){
        const float uc=hand*1.085f;
        box(uc,1.249f,1.51f,2.37f,.335f,.047f,ink);
        for(float offset:{-.323f,.323f})
            box(uc+offset,1.057f,1.51f,2.372f,.031f,.239f,cedar);
        for(int row=0;row<4;++row){
            const float shelfY=1.51f+.279f*float(row);
            box(uc,1.051f,shelfY,shelfY+.044f,.35f,.255f,oak);
            box(uc,.789f,shelfY+.012f,shelfY+.036f,.35f,.009f,metal);
            if(row==3)continue;
            const float shift=hand*(row==0?.032f:row==1?-.017f:.004f);
            const float py=shelfY+.044f;
            const float thickness=(row==1&&hand>0.f)?.075f:.138f;
            box(uc+shift,.981f,py,py+thickness,.235f,.193f,page*.82f);
            box(uc+shift,.98f,py+thickness-.028f,py+thickness+.004f,.241f,.207f,page);
            box(uc+shift,.77f,py,py+thickness+.005f,.029f,.012f,row==1?teal:wax);
            for(float edge:{-1.f,1.f})
                beam(point(uc+shift+edge*.226f,py+thickness,.758f),
                     point(uc+shift,py+.02f,.758f),.007f,metal);
        }
        box(uc,1.055f,2.39f,2.43f,.366f,.263f,teal);
        box(uc,1.055f,2.43f,2.449f,.372f,.264f,metal);
        for(float postEdge:{-.134f,.134f})
            box(2.25f*hand+postEdge,.712f,.48f,3.54f,.014f,.011f,metal);
        for(int tier=0;tier<2;++tier){
            const float low=.305f+float(tier)*.517f;
            const float drawer=hand*.925f;
            for(float rail:{.039f,.423f})
                box(drawer,.174f,low+rail,low+rail+.014f,.392f,.014f,metal);
            for(float corner:{-.372f,.372f})
                box(drawer+corner,.174f,low+.05f,low+.428f,.01f,.014f,cedar);
            box(drawer,.122f,low+.168f,low+.193f,.099f,.019f,foil);
        }
        // A bracket carries the outer pennant from the crossbeam. The wind
        // weight is exactly zero on the stitched top edge, including its hem.
        const float mount=hand*2.722f;
        beam(point(hand*2.25f,3.16f,.86f),point(mount,3.718f,.86f),.062f,oak);
        box(mount,.85f,3.548f,3.662f,.024f,.024f,foil);
        beam(point(mount-.294f,3.558f,.85f),point(mount+.294f,3.558f,.85f),.031f,metal);
        const auto cloth=[&](float s,float t){
            const float y=3.558f-t*(1.54f+.19f*(1.f-std::abs(s*2.f-1.f)));
            const float z=.85f+t*(.063f*std::sin(s*6.283185f+t*2.2f)+.058f*hand);
            const V pos=point(mount+(s-.5f)*.503f+.046f*t*hand,y,z);
            return Vertex{pos,{1,0,0},hand<0.f?teal:rgb(62,83,130),64.f,0.f,s,t};
        };
        for(int row=0;row<12;++row)for(int col=0;col<6;++col){
            const float s0=float(col)/6.f,s1=float(col+1)/6.f;
            const float t0=float(row)/12.f,t1=float(row+1)/12.f;
            const Vertex tl=cloth(s0,t0),tr=cloth(s1,t0),bl=cloth(s0,t1),br=cloth(s1,t1);
            bank.vertices.insert(bank.vertices.end(),{tl,bl,br,tl,br,tr});
        }
        // Raised ridge end and a swept brass return, tied into both roof faces.
        const V cornerSeat=roof(hand*3.05f,0.f,1.f,.042f);
        const V cornerTip=cornerSeat+V{0,.202f,hand*.143f};
        beam(cornerSeat,cornerTip,.058f,metal);
        beam(cornerTip,cornerTip+V{0,.037f,hand*.139f},.037f,foil);
        for(float roofSide:{-1.f,1.f}){
            for(int rib=0;rib<6;++rib){
                const float lo=float(rib)/6.f,hi=float(rib+1)/6.f;
                beam(roof(hand*3.03f,lo,roofSide,.051f),roof(hand*3.03f,hi,roofSide,.051f),.034f,metal);
            }
        }
        for(int block=0;block<3;++block){
            const float sy=3.41f+.091f*float(block);
            box(hand*2.25f,.89f,sy,sy+.082f,.218f+.083f*float(block),.219f,block==1?metal:oak);
        }
        // A brass rhombus and a narrow fringe repeat the seal motif.
        const float lamp=hand*1.95f;
        for(float edge:{-1.f,1.f}){
            beam(point(lamp,3.142f,-1.082f),point(lamp+.164f*edge,2.932f,-1.082f),.012f,metal);
            beam(point(lamp+.164f*edge,2.932f,-1.082f),point(lamp,2.722f,-1.082f),.012f,metal);
            beam(point(lamp+.038f*edge,2.372f,-.86f),point(lamp+.082f*edge,2.114f,-.86f),.013f,wax);
        }
        box(lamp,-.86f,3.403f,3.45f,.204f,.193f,metal);
        box(lamp,-.86f,2.404f,2.452f,.205f,.191f,metal);
        // Raised repeating folded-paper inlay, backed by the front fascia.
        for(int mark=0;mark<6;++mark){
            const float stud=hand*(.929f+float(mark)*.241f);
            const float lift=.345f*std::pow(std::abs(stud)/3.05f,4.f);
            const float cy=3.797f+lift;
            beam(point(stud-.10f,cy+.05f,-1.173f),point(stud,cy-.034f,-1.173f),.013f,foil);
            beam(point(stud,cy-.034f,-1.173f),point(stud+.10f,cy+.05f,-1.173f),.013f,foil);
        }
    }
}
// Hand-laid slate with offset joints, recessed bedding, drain channels and
// bronze route marks. Use the visible terrain triangles at every joint.
inline void layLetterWalk(Mesh& bank){
    using Lane=LetterWalk;
    const auto& grid=shoreSurfaceGrid();
    const auto point=[&](float x,float u,float lift){
        const float z=Lane::centre+u;
        return V{x,grid.height(x,z)+lift,z};
    };
    const auto slab=[&](float nearX,float farX,float u0,float u1,float raise,V shade){
        const V a=point(nearX,u0,raise),b=point(nearX,u1,raise);
        const V c=point(farX,u1,raise),e=point(farX,u0,raise);
        const V sink{0,-.112f,0};
        bank.quad(a,e,c,b,shade,26);
        bank.quad(a,b,b+sink,a+sink,shade*.68f,26);
        bank.quad(e,e+sink,c+sink,c,shade*.57f,26);
        bank.quad(a,a+sink,e+sink,e,shade*.79f,26);
        bank.quad(b,c,c+sink,b+sink,shade*.72f,26);
    };
    constexpr int courses=16;
    constexpr float depth=(Lane::firstStone-Lane::top)/courses;
    const V brass=rgb(218,166,81),slate=rgb(74,91,100),jade=rgb(41,104,102);
    for(int row=0;row<courses;++row){
        const float front=Lane::firstStone-row*depth,back=front-depth;
        const float lift=.044f;
        slab(front,back,-1.62f,1.62f,.012f,slate*.73f);
        const float split=row%2?.323f:-.323f;
        const float cuts[]={-1.29f,split-.645f,split,split+.645f,1.29f};
        for(int col=0;col<4;++col){
            const float wear=rand01(unsigned(1781+col*11+row*71));
            const V stone=mix(rgb(128,145,144),rgb(219,198,159),wear*.79f);
            slab(front-.009f,back+.009f,cuts[col]+.009f,cuts[col+1]-.009f,lift,stone);
        }
        for(float side:{-1.f,1.f}){
            const float u=side*1.486f;
            slab(front-.009f,back+.009f,u-.13f,u+.13f,.073f,row%4==0?jade:slate);
            const float inlay=side*1.396f;
            slab(front-.01f,back+.01f,inlay-.017f,inlay+.017f,.082f,brass);
            if(row%4==0){
                const float mid=(front+back)*.5f;
                bank.quad(point(mid+.125f,u,.085f),point(mid,u-.068f,.085f),
                    point(mid-.125f,u,.085f),point(mid,u+.068f,.085f),brass);
            }
        }
    }
}
inline Mesh makeClockGate(){
    using G=ClockGate;
    Mesh mesh;
    layClockCourt(mesh);
    layLetterWalk(mesh);
    layReplyShelter(mesh);
    const auto& grid=shoreSurfaceGrid();
    const float cy=G::spring();
    const V mortar=rgb(91,88,90),basalt=rgb(70,81,86),cream=rgb(229,210,169);
    const V stone=rgb(188,169,141),chalk=rgb(240,224,185),deep=rgb(30,62,72);
    const V enamel=rgb(38,110,113),bronze=rgb(157,106,60),gold=rgb(238,181,91);
    const auto pt=[&](float u,float v,float depth){return V{G::x+u,cy+v,G::z+depth};};
    const auto block=[&](float x0,float x1,float bottom,float top,float d0,float d1,V paint,float mat=0.f){
        const V a=pt(x0,bottom,d0),b=pt(x1,bottom,d0),c=pt(x1,bottom,d1),d=pt(x0,bottom,d1);
        const V h{0,top-bottom,0};
        mesh.quad(a,a+h,b+h,b,paint,mat);
        mesh.quad(b,b+h,c+h,c,paint*.87f,mat);
        mesh.quad(c,c+h,d+h,d,paint,mat);
        mesh.quad(d,d+h,a+h,a,paint*.92f,mat);
        mesh.quad(a+h,d+h,c+h,b+h,paint*1.05f,mat);
        mesh.quad(a,b,c,d,paint*.66f,mat);
    };
    const auto polar=[&](float a,float radius,float depth,float center){
        return pt(radius*std::cos(a),center+radius*std::sin(a),depth);
    };
    const auto arc=[&](float a,float b,float r0,float r1,float depth,float center,V paint,float mat=0.f){
        const float u=depth>0?a:b,v=depth>0?b:a;
        mesh.quad(polar(u,r0,depth,center),polar(u,r1,depth,center),
                  polar(v,r1,depth,center),polar(v,r0,depth,center),paint,mat);
    };
    const auto archStone=[&](float a,float b,float r0,float r1,float half,V paint,float mat,
                             bool closeStart=true,bool closeEnd=true){
        arc(a,b,r0,r1,half,0,paint,mat);
        arc(a,b,r0,r1,-half,0,paint,mat);
        mesh.quad(polar(a,r0,-half,0),polar(a,r0,half,0),polar(b,r0,half,0),polar(b,r0,-half,0),paint*.67f,mat);
        mesh.quad(polar(a,r1,half,0),polar(a,r1,-half,0),polar(b,r1,-half,0),polar(b,r1,half,0),paint,mat);
        if(closeStart)mesh.quad(polar(a,r0,-half,0),polar(a,r1,-half,0),
                                polar(a,r1,half,0),polar(a,r0,half,0),mortar);
        if(closeEnd)mesh.quad(polar(b,r0,half,0),polar(b,r1,half,0),
                              polar(b,r1,-half,0),polar(b,r0,-half,0),mortar);
    };
    for(float sign:{-1.f,1.f}){
        const float x=sign*G::axis,source=sign<0?0.f:1.f;
        float base=0.f;
        for(float u:{-.56f,.56f})for(float v:{-.64f,.64f})
            base=std::min(base,grid.height(G::x+x+u,G::z+v)-cy-.175f);
        const auto slab=[&](float half,float low,float high,float depth,V tint,float material=0.f){
            block(x-half,x+half,low,high,-depth,depth,tint,material);
        };
        slab(.555f,base,base+.61f,.634f,basalt,26);
        slab(.526f,base+.57f,base+.73f,.601f,cream,26);
        slab(.467f,base+.73f,base+.86f,.566f,bronze);
        slab(.39f,base+.858f,-.22f,.475f,mortar);
        for(int k=0;k<8;++k){
            const float lo=mix(base+.84f,-.19f,k/8.f);
            const float hi=mix(base+.84f,-.19f,(k+1)/8.f);
            const V tint=mix(stone,chalk,rand01(631u+47u*k)*.78f);
            slab(.421f,lo+.009f,hi-.009f,G::depth,tint,26);
        }
        slab(.48f,-.333f,-.16f,.56f,enamel);
        slab(.49f,-.169f,-.115f,.572f,gold);
        slab(.541f,-.117f,.031f,.614f,cream,26);
        for(float face:{-1.f,1.f}){
            const auto inset=[&](float u,float half,float lo,float hi,float depth,V paint,float mat=0.f){
                block(x+u-half,x+u+half,lo,hi,face*depth-.012f,face*depth+.012f,paint,mat);
            };
            inset(0,.176f,base+.82f,-.29f,.519f,deep);
            for(float trim:{-.151f,.151f})inset(trim,.014f,base+.85f,-.32f,.549f,gold);
            for(int k=0;k<8;++k){
                const float low=mix(base+.89f,-.34f,k/8.f);
                const float high=mix(base+.89f,-.34f,(k+1)/8.f);
                inset(0,.057f,low+.021f,high-.021f,.554f,{source,.10f+k*.03f,0},38);
            }
            // The pawls travel outwards inside shallow brass runners.
            // Never extend across the gap, which is walkable even before sync.
            const float pawlY=-1.34f;
            inset(0,.357f,pawlY-.183f,pawlY+.183f,.568f,deep);
            for(float lip:{-.168f,.168f})
                inset(0,.37f,pawlY+lip-.023f,pawlY+lip+.023f,.594f,bronze);
            for(float end:{-.336f,.336f})
                inset(end,.026f,pawlY-.151f,pawlY+.151f,.598f,chalk,26);
            // Opening exposes the gold keeper beneath the moving tooth.
            inset(-sign*.158f,.066f,pawlY-.088f,pawlY+.088f,.583f,gold);
            const size_t pawlStart=mesh.vertices.size();
            inset(-sign*.158f,.128f,pawlY-.133f,pawlY+.133f,.604f,bronze,38);
            inset(-sign*.158f,.089f,pawlY-.102f,pawlY+.102f,.623f,cream,38);
            const size_t pawlLens=mesh.vertices.size();
            inset(-sign*.158f,.044f,pawlY-.077f,pawlY+.077f,.640f,{source,.48f,0},38);
            for(size_t j=pawlStart;j<mesh.vertices.size();++j){
                mesh.vertices[j].u=sign*.316f;
                mesh.vertices[j].v=j<pawlLens?1.f:0.f;
            }
            for(int k=0;k<2;++k)inset(0,.238f,-.93f+.38f*k,-.866f+.38f*k,.546f,bronze);
            inset(0,.126f,-.864f,-.558f,.562f,enamel);
            for(int k=0;k<(sign<0?1:2);++k)
                inset(sign<0?0.f:(k?.045f:-.045f),.021f,-.821f,-.6f,.583f,chalk,2);
        }
    }
    constexpr int count=32;
    for(int k=0;k<count;++k){
        const float a=PI*k/count,b=PI*(k+1)/count;
        const float lip=k%4==0?.042f:.008f;
        archStone(a,b,G::inner+.01f,G::outer-.045f,.485f,mortar,0,k==0,k+1==count);
        archStone(a+.003f,b-.003f,G::inner,G::outer+lip,G::depth,mix(stone,chalk,rand01(313u+k*41u)),26);
        const float channel=k<16?1.f:0.f;
        const float timing=.33f+.62f*(k<16?k:31-k)/15.f;
        for(float face:{-1.f,1.f}){
            arc(a,b,2.155f,2.699f,face*.517f,0,enamel);
            arc(a,b,2.154f,2.2f,face*.528f,0,gold);
            arc(a,b,2.647f,2.706f,face*.529f,0,bronze);
            arc(a+.007f,b-.007f,2.282f,2.434f,face*.533f,0,{channel,timing,0},38);
            arc(a+.037f,b-.037f,2.48f,k%4?2.576f:2.649f,face*.541f,0,gold);
            if(k%4==0)arc(a+.027f,b-.027f,2.744f,2.89f,face*.519f,0,bronze);
        }
    }
    // Clock medallion, with hands meeting at twelve as both footprints align.
    constexpr float hub=2.73f;
    for(int k=0;k<48;++k){
        const float a=2*PI*k/48,b=2*PI*(k+1)/48;
        mesh.quad(polar(a,.776f,.674f,hub),polar(a,.776f,-.674f,hub),
                  polar(b,.776f,-.674f,hub),polar(b,.776f,.674f,hub),bronze);
        for(float face:{-1.f,1.f}){
            const float z=face*.675f;
            arc(a,b,.0001f,.776f,z,hub,deep);
            arc(a,b,.687f,.778f,face*.682f,hub,gold);
            arc(a,b,.621f,.685f,face*.689f,hub,enamel);
            if(k%4==0)arc(a-.036f,a+.036f,k%12==0?.452f:.532f,.627f,face*.697f,hub,cream,2);
            arc(a,b,.0001f,.089f,face*.759f,hub,gold,2);
        }
    }
    for(float face:{-1.f,1.f})for(float hand:{-1.f,1.f}){
        const float depth=face*(hand<0?.721f:.738f);
        const float mat=hand<0?39.f:40.f;
        const V tint=hand<0?rgb(137,249,231):gold;
        const auto handPoint=[&](float x,float y){return pt(x,hub+y,depth);};
        const size_t begin=mesh.vertices.size();
        mesh.quad(handPoint(-.031f,-.107f),handPoint(.031f,-.107f),
                  handPoint(.032f,.389f),handPoint(-.032f,.389f),tint,mat);
        mesh.tri(handPoint(-.076f,.368f),handPoint(.076f,.368f),
                 handPoint(0,hand<0?.565f:.496f),tint,mat);
        for(size_t i=begin;i<mesh.vertices.size();++i){
            mesh.vertices[i].u=G::x;
            mesh.vertices[i].v=cy+hub;
        }
    }
    return mesh;
}
inline Mesh makeVaultInlays(){
    Mesh mesh;
    const auto& grid=shoreSurfaceGrid();
    for(int index=0;index<2;++index){
        const V at=vaultPlate(index);
        const float material=36.f+index;
        const auto point=[&](float x,float z,float lift){
            const float px=at.x+x,pz=at.z+z;
            return V{px,grid.height(px,pz)+lift+.013f,pz};
        };
        const auto radial=[&](float angle,float radius,float lift){
            return point(std::cos(angle)*radius,std::sin(angle)*radius,lift);
        };
        const auto strip=[&](float a,float b,float inner,float outer,float lift,V tint,float mat){
            mesh.quad(radial(a,inner,lift),radial(b,inner,lift),radial(b,outer,lift),radial(a,outer,lift),tint,mat);
        };
        const V bronze=rgb(181,138,89),edge=rgb(39,65,73),core=rgb(114,78,186);
        const V porcelain=rgb(211,204,171);
        constexpr float contactRadius=1.35f;
        for(int part=0;part<72;++part){
            const float a=2*PI*part/72,b=2*PI*(part+1)/72;
            strip(a,b,1.190f,1.397f,.048f,edge,0);
            mesh.quad(radial(a,contactRadius,.068f),radial(b,contactRadius,.068f),
                      radial(b,1.402f,.042f),radial(a,1.402f,.042f),bronze);
            strip(a,b,1.258f,contactRadius,.067f,core,material);
            if(part%3==0)strip(a,b,1.084f,1.21f,.07f,part%9?bronze:porcelain,0);
            // Two sweeps climb from the near edge toward the gate. Channel
            // timing comes from the same uninterrupted hold as the clock.
            if(part%6!=5){
                const float timing=.04f+.92f*(.5f+.5f*std::sin((a+b)*.5f));
                strip(a,b,.797f,.917f,.061f,{float(index),timing,0},38.f);
            }
        }
        // Only the central plunger moves. Its skirt stays inside the socket
        // at both travel limits. UV encodes travel and opaque vs luminous.
        const size_t plungerStart=mesh.vertices.size();
        for(int part=0;part<36;++part){
            const float a=2*PI*part/36,b=2*PI*(part+1)/36;
            mesh.tri(point(0,0,.063f),radial(b,.21f,.063f),radial(a,.21f,.063f),edge,material);
            strip(a,b,.21f,.42f,.063f,edge,material);
            strip(a,b,.42f,.615f,.063f,edge,material);
            strip(a,b,.615f,.677f,.063f,porcelain,material);
            mesh.quad(radial(a,.677f,.063f),radial(b,.677f,.063f),
                      radial(b,.724f,.044f),radial(a,.724f,.044f),bronze,material);
            mesh.quad(radial(a,.724f,.044f),radial(b,.724f,.044f),
                      radial(b,.724f,.008f),radial(a,.724f,.008f),edge,material);
        }
        const size_t glyphStart=mesh.vertices.size();
        const auto bar=[&](float left,float right,float nearZ,float farZ){
            // Match the local slope instead of bridging the full glyph span.
            const int steps=farZ-nearZ>.21f?4:1;
            for(int s=0;s<steps;++s){
                const float z0=mix(nearZ,farZ,float(s)/steps),z1=mix(nearZ,farZ,float(s+1)/steps);
                mesh.quad(point(left,z0,.074f),point(left,z1,.074f),
                          point(right,z1,.074f),point(right,z0,.074f),rgb(238,218,255),material);
            }
        };
        for(int j=0;j<=index;++j){
            const float x=(j-index*.5f)*.325f;
            bar(x-.052f,x+.052f,-.308f,.308f);
            for(float z:{-.35f,.35f})bar(x-.13f,x+.13f,z-.042f,z+.042f);
        }
        for(size_t j=plungerStart;j<mesh.vertices.size();++j){
            mesh.vertices[j].u=.018f;
            mesh.vertices[j].v=j<glyphStart?1.f:0.f;
        }
    }
    return mesh;
}
inline Mesh makeTidePost(){
    Mesh m;
    const auto footprint=TidePostWalls;
    const float cx=(footprint.west+footprint.east)*.5f,cz=(footprint.aft+footprint.fore)*.5f;
    const float hx=footprint.east-cx,hz=footprint.fore-cz;
    const float base=tidePostFoundation();
    constexpr float rise=1.24f;
    const V dark=rgb(52,45,43),oak=rgb(119,83,54),edge=rgb(153,117,75);
    const V cream=rgb(201,160,104),lime=rgb(107,119,115),iron=rgb(55,74,79);
    const V ember=rgb(255,191,98),glass=rgb(92,157,154);
    const auto p=[&](float x,float y,float z){return V{cx+x,base+y*rise,cz+z};};
    const auto box=[&](float x0,float x1,float z0,float z1,float low,float high,V top,V side){
        shipDeckSlab(m,p(x0,high,z0),p(x0,high,z1),p(x1,high,z1),p(x1,high,z0),(high-low)*rise,top,side);
    };
    const auto face=[&](float x,float z0,float z1,float low,float high,V color,float material=0.f){
        m.quad(p(x,low,z0),p(x,high,z0),p(x,high,z1),p(x,low,z1),color,material);
    };
    const V granite=rgb(112,119,112),salt=rgb(206,191,158),chalk=rgb(228,210,168);
    const V bronze=rgb(162,101,51),gold=rgb(237,180,92),teal=rgb(42,101,104);
    const V tar=rgb(42,52,60),sea=rgb(104,177,157),pine=rgb(128,83,48);
    // Oriented square timbers. Lengths in the transformed direction are world units.
    const auto timber=[&](V from,V to,float radius,V color,float material=34.f){
        const V axis=unit(to-from);
        const V u=unit(cross(axis,std::abs(axis.y)>.92f?V{1,0,0}:V{0,1,0}))*radius;
        const V v=cross(axis,u);
        const V corners[]={u+v,v-u,(u+v)*-1.f,u-v};
        for(int k=0;k<4;++k){
            const V a=corners[k],b=corners[(k+1)%4];
            m.quad(from+a,from+b,to+b,to+a,color,material);
        }
        m.quad(to+corners[0],to+corners[1],to+corners[2],to+corners[3],color,material);
        m.quad(from+corners[3],from+corners[2],from+corners[1],from+corners[0],color*.84f,material);
    };
    // Dressed footings extend through the lowest triangle under each pier.
    const auto& groundMesh=shoreSurfaceGrid();
    const auto soil=[&](float x,float z){return (groundMesh.height(cx+x,cz+z)-base)/rise;};
    const auto foot=[&](float x,float z){
        float lo=soil(x,z),hi=lo;
        for(float dx:{-.317f,.317f})for(float dz:{-.317f,.317f}){
            const float y=soil(x+dx,z+dz);
            lo=std::min(lo,y);hi=std::max(hi,y);
        }
        const float cap=std::min(.185f,hi+.31f);
        box(x-.326f,x+.326f,z-.326f,z+.326f,lo-.23f,cap-.055f,granite,iron);
        const int courses=std::max(1,int(std::ceil((cap-lo+.14f)/.223f)));
        for(int i=0;i<courses;++i){
            const float bottom=mix(lo-.18f,cap-.044f,float(i)/courses);
            const float top=mix(lo-.18f,cap-.044f,float(i+1)/courses);
            const V stone=mix(granite,salt,.27f+.34f*rand01(264u+i*47u));
            box(x-.34f,x+.34f,z-.34f,z+.34f,bottom+.009f,top,stone,stone*.86f);
        }
        box(x-.369f,x+.369f,z-.369f,z+.369f,cap-.064f,cap+.036f,salt,lime);
        if(cap<.12f){
            box(x-.19f,x+.19f,z-.19f,z+.19f,cap+.03f,.33f,pine,oak);
            box(x-.212f,x+.212f,z-.212f,z+.212f,cap+.033f,cap+.123f,bronze,teal);
        }
        box(x-.245f,x+.245f,z-.245f,z+.245f,.126f,.338f,edge,dark);
        return cap;
    };
    constexpr float pierSpacing=.35f;
    const float rows[4]={-hz,-hz*pierSpacing,hz*pierSpacing,hz};
    float levels[3][4]{};
    for(int i=0;i<3;++i)for(int j=0;j<4;++j)levels[i][j]=foot((i-1)*hx,rows[j]);
    const auto bracedBay=[&](float x0,float z0,float x1,float z1,float low0,float low1){
        timber(p(x0,.21f,z0),p(x1,.21f,z1),.126f,oak);
        const float start=std::max(low0,low1)+.14f;
        if(start>-.19f)return;
        const float midX=(x0+x1)*.5f,midZ=(z0+z1)*.5f;
        timber(p(x0,start,z0),p(midX,.18f,midZ),.083f,pine);
        timber(p(x1,start,z1),p(midX,.18f,midZ),.083f,pine);
        if(start<-.57f){
            timber(p(x0,start,z0),p(x1,start,z1),.067f,teal);
            timber(p(midX,start,midZ),p(midX,.17f,midZ),.055f,bronze);
        }
    };
    for(int i:{0,2})for(int j=0;j<3;++j)
        bracedBay((i-1)*hx,rows[j],(i-1)*hx,rows[j+1],levels[i][j],levels[i][j+1]);
    for(int j:{0,3})for(int i=0;i<2;++i)
        bracedBay((i-1)*hx,rows[j],i*hx,rows[j],levels[i][j],levels[i+1][j]);
    // Recessed salt-stone basement, with a staggered bond under the timber floor.
    for(float side:{-1.f,1.f}){
        for(int axis=0;axis<2;++axis){
            const float span=axis?hz:hx,depth=(axis?hx:hz)-.245f;
            const auto wall=[&](float left,float right,float low,float high,float offset,V color){
                const float ab=side*(depth+offset);
                if(axis)box(ab-.067f,ab+.067f,left,right,low,high,color,color*.91f);
                else box(left,right,ab-.067f,ab+.067f,low,high,color,color*.91f);
            };
            float low=.22f;
            for(int i=0;i<=16;++i){
                const float u=mix(-span,span,i/16.f);
                low=std::min(low,axis?soil(side*depth,u):soil(u,side*depth));
            }
            if(low>.15f)continue;
            wall(-span,span,low-.24f,.298f,-.048f,iron);
            for(int row=0;row<32;++row){
                const float y=.246f-row*.283f;
                if(y<low-.24f)break;
                const float lengthStone=span*.25f;
                for(int k=-1;k<8;++k){
                    const float left=-span+(k+(row%2)*.5f)*lengthStone;
                    const float a=std::max(left,-span)+.009f,b=std::min(left+lengthStone,span)-.009f;
                    if(b<=a)continue;
                    const float f=rand01(761u+uint32_t(row*47+k+1+axis*391));
                    wall(a,b,y-.27f,y,.014f*f,mix(granite,salt,.23f+.5f*f));
                }
            }
        }
    }
    box(-hx-.09f,hx+.10f,-hz-.09f,hz+.09f,.28f,.45f,lime,iron);
    box(-hx,hx,-hz,hz,.45f,3.08f,oak,dark);
    for(int row=0;row<10;row++){
        const float y=.47f+row*.253f;
        for(int i=0;i<7;i++){
            const float z0=mix(-hz,hz,i/7.f),z1=mix(-hz,hz,(i+1)/7.f);
            const V plank=mix(oak,edge,rand01(uint32_t(41+row*71+i*13))*.48f);
            if(i<3||i>4||y>2.68f)face(hx+.008f,z0+.012f,z1-.012f,y,y+.232f,plank,34);
            m.quad(p(-hx-.008f,y,z0+.012f),p(-hx-.008f,y+.23f,z0+.012f),
                p(-hx-.008f,y+.23f,z1-.012f),p(-hx-.008f,y,z1-.012f),plank*.83f,34);
        }
        for(float side:{-1.f,1.f}){
            const float z=side*(hz+.009f);
            const float xStart=side*(-hx+.04f);
            m.quad(p(xStart,y,z),p(-xStart,y,z),p(-xStart,y+.229f,z),p(xStart,y+.229f,z),
                mix(oak,dark,rand01(uint32_t(row*109+13))*.42f),34);
        }
    }
    for(float x:{-hx,hx}){
        for(float z:{-hz,hz})
            box(x-.12f,x+.12f,z-.12f,z+.12f,.39f,3.28f,edge,oak);
    }
    for(float y:{.57f,3.08f})
        box(-hx-.11f,hx+.11f,-hz-.11f,hz+.11f,y-.09f,y+.09f,edge,dark);
    for(float side:{-1.f,1.f}){
        const float z=side*1.19f;
        face(hx+.033f,z-.435f,z+.435f,1.26f,2.52f,edge);
        face(hx+.042f,z-.342f,z+.342f,1.40f,2.35f,ember*.65f,2);
        for(float dz:{-.30f,-.030f,.30f})
            face(hx+.057f,z+dz-.023f,z+dz+.023f,1.40f,2.37f,oak);
        face(hx+.057f,z-.34f,z+.34f,1.76f,1.81f,oak);
        box(hx+.028f,hx+.24f,z-.46f,z+.46f,1.23f,1.36f,cream,oak);
        const float cap=side*(hz+.006f);
        m.tri(p(-hx,3.07f,cap),p(0,4.71f,cap),p(hx,3.07f,cap),oak);
        for(float dz:{-.52f,.52f}){
            const float end=side*(hz+.024f);
            m.quad(p(dz-.042f,3.08f,end),p(dz+.042f,3.08f,end),
                p(dz+.042f,4.24f,end),p(dz-.042f,4.24f,end),edge);
        }
    }
    face(hx+.017f,-.613f,.613f,.452f,3.028f,iron);
    face(hx+.022f,-.535f,.535f,.46f,2.923f,rgb(70,105,99));
    for(float z:{-.49f,-.245f,.0f,.245f,.49f})
        face(hx+.035f,z-.014f,z+.014f,.48f,2.904f,iron);
    box(hx+.021f,hx+.12f,.259f,.342f,1.38f,1.49f,cream,oak);
    // Deep jambs and copper drip caps surround the original lit panes. All
    // returns end inside the existing sill and wall clearance.
    for(float side:{-1.f,1.f}){
        const float z=side*1.19f;
        for(float jamb:{-.374f,.374f}){
            box(hx+.027f,hx+.143f,z+jamb-.031f,z+jamb+.031f,1.355f,2.43f,cream,teal);
            timber(p(hx+.151f,1.367f,z+jamb),p(hx+.151f,2.407f,z+jamb),.012f,bronze,131.f);
        }
        box(hx+.016f,hx+.182f,z-.454f,z+.454f,2.365f,2.428f,teal,dark);
        const V a=p(hx+.012f,2.519f,z-.49f),b=p(hx+.212f,2.418f,z-.49f);
        const V span{0,0,.98f};
        m.quad(a,a+span,b+span,b,teal,131);
        timber(b,b+span,.016f,bronze,131.f);
        timber(a,b,.018f,edge,131.f);
        timber(a+span,b+span,.018f,edge,131.f);
        for(float dy:{1.495f,2.176f})
            timber(p(hx+.078f,dy,z-.368f),p(hx+.078f,dy,z+.368f),.016f,oak,131.f);
        box(hx+.022f,hx+.157f,side*.578f-.038f,side*.578f+.038f,.465f,2.979f,edge,teal);
    }
    // Three enamel envelopes correspond to escort, frequency and flight.
    // They are above the existing door and do not close the porch entrance.
    box(hx+.038f,hx+.169f,-.62f,.62f,2.522f,2.928f,edge,tar);
    for(int route=0;route<3;++route){
        const float z=(route-1)*.374f;
        box(hx+.163f,hx+.189f,z-.157f,z+.157f,2.612f,2.835f,gold,bronze);
        const V a=p(hx+.192f,2.643f,z-.132f),b=p(hx+.192f,2.805f,z-.132f);
        const V across{0,0,.264f};
        arrivalInset(m,a,b,b+across,a+across,chalk,131.f,float(1u<<route));
        const V apex=p(hx+.202f,2.70f,z);
        timber(b,apex,.009f,iron,131.f);
        timber(b+across,apex,.009f,iron,131.f);
    }
    // A timber stoop with stepped stone foundations, bronze edge strips
    // and an open approach at the uphill end. Only this part uses world Y.
    const TidePorch& porch=tidePorch();
    const float left=TidePorch::west,right=TidePorch::east;
    const float landing=TidePorch::sill,rear=TidePorch::back;
    const float first=porch.start(),deck=porch.top;
    const auto slab=[&](float ax,float bx,float az,float bz,float y0,float y1,V color,V fascia){
        if(y1<=y0+.0005f)return;
        shipDeckSlab(m,{ax,y1,az},{ax,y1,bz},{bx,y1,bz},{bx,y1,az},y1-y0,color,fascia);
    };
    const auto blockFoot=[&](float x,float z,float height){
        float ground=groundMesh.height(x,z);
        for(float dx:{-.175f,.175f})for(float dz:{-.175f,.175f})
            ground=std::min(ground,groundMesh.height(x+dx,z+dz));
        slab(x-.196f,x+.196f,z-.185f,z+.185f,ground-.21f,ground+.165f,salt,granite);
        slab(x-.155f,x+.155f,z-.15f,z+.15f,ground+.16f,ground+.24f,granite,teal);
        slab(x-.112f,x+.112f,z-.11f,z+.11f,ground+.22f,height,oak,dark);
        slab(x-.135f,x+.135f,z-.133f,z+.133f,height-.213f,height-.094f,bronze,teal);
    };
    slab(left,right,landing,rear,deck-.263f,deck-.095f,oak,dark);
    for(int row=0;row<9;++row){
        const float a=mix(landing,rear,row/9.f),b=mix(landing,rear,(row+1)/9.f);
        slab(left,right,a+.005f,b-.005f,deck-.103f,deck,mix(edge,cream,.13f+.41f*rand01(917u+row)),oak);
    }
    slab(left,right,landing,landing+.043f,deck-.097f,deck+.004f,gold,bronze);
    for(float x:{left+.20f,right-.145f}){
        for(float z:{landing+.116f,rear-.143f})blockFoot(x,z,deck-.146f);
        const float under=std::max(groundMesh.height(x,landing+.12f),groundMesh.height(x,rear-.14f))+.19f;
        if(under<deck-.78f){
            timber({x,under,landing+.13f},{x,deck-.214f,rear-.15f},.079f,pine);
            timber({x,under,rear-.15f},{x,deck-.214f,landing+.13f},.075f,pine);
        }
    }
    const float railX=right-.10f;
    const auto railPost=[&](float x,float z,float y,bool lamp){
        slab(x-.087f,x+.087f,z-.087f,z+.087f,y-.15f,y+1.11f,oak,dark);
        slab(x-.103f,x+.103f,z-.103f,z+.103f,y+.077f,y+.22f,bronze,teal);
        slab(x-.117f,x+.117f,z-.117f,z+.117f,y+1.076f,y+1.156f,gold,teal);
        if(lamp){
            slab(x-.128f,x+.128f,z-.128f,z+.128f,y+1.146f,y+1.234f,bronze,iron);
            for(int k=0;k<4;++k){
                const float a=PI*(.25f+.5f*k),b=a+PI*.5f;
                const V a0{x+.158f*std::cos(a),y+1.231f,z+.158f*std::sin(a)};
                const V b0{x+.158f*std::cos(b),y+1.231f,z+.158f*std::sin(b)};
                const V h{0,.283f,0};
                m.quad(a0,a0+h,b0+h,b0,ember,2);
                timber(a0,a0+h,.018f,iron,0);
                const V eaveA{x+.24f*std::cos(a),y+1.514f,z+.24f*std::sin(a)};
                const V eaveB{x+.24f*std::cos(b),y+1.514f,z+.24f*std::sin(b)};
                m.tri(eaveA,{x,y+1.69f,z},eaveB,teal);
            }
            slab(x-.033f,x+.033f,z-.033f,z+.033f,y+1.648f,y+1.744f,gold,bronze);
        }
    };
    const float footZ=first+TidePorch::tread*.50f;
    const float upperZ=landing+TidePorch::tread*.50f;
    for(int j=0;j<porch.steps;++j){
        const float az=first+j*TidePorch::tread,bz=az+TidePorch::tread;
        const float y=porch.level(j);
        const float ground=std::min({groundMesh.height(left,az),groundMesh.height(left,bz),
            groundMesh.height(right,bz),groundMesh.height(right,az)})-.17f;
        slab(left+.10f,right-.126f,az+.024f,bz+.014f,ground,y-.085f,granite,granite*.91f);
        slab(left+.091f,right-.116f,az+.012f,az+.082f,y-porch.riser-.1f,y-.082f,oak,pine);
        slab(left,right,az+.003f,bz-.003f,y-.093f,y,mix(edge,cream,.34f+.19f*rand01(53u+j)),dark);
        slab(left,right,az+.004f,az+.041f,y-.064f,y+.003f,gold,bronze);
        if(!j||j==porch.steps/2){
            railPost(railX,az+TidePorch::tread*.5f,y,!j);
            blockFoot(railX,az+TidePorch::tread*.5f,y-.086f);
        }
    }
    railPost(railX,upperZ,deck,false);
    railPost(railX,rear-.117f,deck,true);
    railPost(left+.195f,rear-.117f,deck,false);
    for(float h:{.433f,1.024f}){
        const V paint=h>.7f?teal:oak;
        const float width=h>.7f?.067f:.039f;
        timber({railX,porch.level(0)+h,footZ},{railX,deck+h,upperZ},width,paint);
        timber({railX,deck+h,upperZ},{railX,deck+h,rear-.117f},width,paint);
        timber({railX,deck+h,rear-.117f},{left+.195f,deck+h,rear-.117f},width,paint);
    }
    timber({right-.145f,porch.level(0)-.17f,footZ},{right-.145f,deck-.17f,upperZ},.112f,oak);
    // Threshold is level with the boards and clears the walker's footprint.
    slab(left,left+.218f,cz-.612f,cz+.612f,deck-.048f,deck+.018f,cream,bronze);

    const float overhang=hx+.48f,halfRoof=hz+.48f;
    const auto roof=[&](float side,float u,float z,float raise){
        return p(side*overhang*u,mix(4.69f,3.12f,u)+raise,z);
    };
    for(float side:{-1.f,1.f}){
        m.quad(roof(side,0,-halfRoof,0),roof(side,1,-halfRoof,0),
            roof(side,1,halfRoof,0),roof(side,0,halfRoof,0),iron);
        for(int row=0;row<9;row++){
            const float u0=row/9.f,u1=(row+1)/9.f;
            const V slate=rgb(58,78,93);
            for(int col=0;col<14;col++){
                const float z0=mix(-halfRoof,halfRoof,col/14.f),z1=mix(-halfRoof,halfRoof,(col+1)/14.f);
                const V tile=mix(slate,rgb(105,132,133),rand01(uint32_t(row*229+col*149+(side>0?191:51)))*.53f);
                const float nearTile=side>0?z1-.008f:z0+.008f,farTile=side>0?z0+.008f:z1-.008f;
                m.quad(roof(side,u0,nearTile,.018f),roof(side,u1,nearTile,.062f),
                    roof(side,u1,farTile,.062f),roof(side,u0,farTile,.018f),tile,35);
                m.quad(roof(side,u1,nearTile,.062f),roof(side,u1,nearTile,.008f),
                    roof(side,u1,farTile,.008f),roof(side,u1,farTile,.062f),tile*.66f);
            }
        }
        box(side*overhang-.067f,side*overhang+.067f,-halfRoof-.03f,halfRoof+.03f,3.02f,3.16f,iron,dark);
    }
    box(-.10f,.10f,-halfRoof,halfRoof,4.67f,4.80f,iron,dark);
    box(-1.0f,-.54f,hz-.83f,hz-.40f,4.05f,5.13f,lime,iron);
    box(-1.09f,-.46f,hz-.90f,hz-.31f,5.09f,5.23f,iron,dark);
    const float sign=hz-.17f;
    box(hx-.01f,hx+.67f,sign-.039f,sign+.039f,2.99f,3.10f,edge,oak);
    for(float side:{-1.f,1.f}){
        const float z=sign+side*.194f;
        timber(p(hx+.486f,2.884f,z),p(hx+.486f,3.015f,sign),.023f,bronze,131.f);
    }
    box(hx+.43f,hx+.55f,sign-.31f,sign+.31f,2.25f,2.91f,cream,iron);
    box(hx+.565f,hx+.583f,sign-.262f,sign+.262f,2.31f,2.85f,glass,iron);
    const float sx=hx+.59f;
    arrivalInset(m,p(sx,2.58f,sign-.17f),p(sx,2.75f,sign),p(sx,2.58f,sign+.17f),
        p(sx,2.40f,sign),rgb(146,219,199),131.f,8.f);
    face(sx+.009f,sign-.105f,sign+.105f,2.558f,2.584f,iron);
    for(float side:{-1.f,1.f}){
        const float z=side*.69f;
        box(hx+.061f,hx+.23f,z-.09f,z+.09f,2.02f,2.33f,cream,iron);
        face(hx+.232f,z-.064f,z+.064f,2.056f,2.28f,ember,2);
    }
    // Gable windows and tide dial face the lighthouse and the upper path.
    for(float side:{-1.f,1.f}){
        const auto post=[&](float x0,float x1,float depth,float thick,float lo,float hi,V color){
            const float z=side*(hz+depth);
            box(x0,x1,z-thick,z+thick,lo,hi,color,color);
        };
        const auto rafter=[&](float x,float y,float u,float v,float depth,float width,V color){
            const float z=side*(hz+depth);
            timber(p(x,y,z),p(u,v,z),width,color);
        };
        post(-hx-.14f,hx+.14f,.151f,.046f,.42f,.52f,teal);
        post(-hx-.14f,hx+.14f,.155f,.049f,.525f,.552f,gold);
        for(float x:{-hx+.03f,-.72f,.72f,hx-.03f}){
            post(x-.083f,x+.083f,.065f,.083f,.55f,3.21f,dark);
            post(x-.041f,x+.041f,.151f,.014f,.63f,3.08f,pine);
            post(x-.11f,x+.11f,.111f,.071f,.68f,.785f,bronze);
        }
        for(float x:{-1.66f,1.66f}){
            post(x-.652f,x+.652f,.063f,.051f,1.175f,2.624f,tar);
            post(x-.597f,x+.597f,.124f,.033f,1.25f,2.565f,teal);
            const float z=side*(hz+.171f);
            for(int col=0;col<3;++col)for(int row=0;row<3;++row){
                const float x0=x-.493f+col*.336f,y0=1.369f+row*.375f;
                const float paneStart=side>0?x0:x0+.308f,paneEnd=side>0?x0+.308f:x0;
                const V warm=mix(rgb(173,103,49),rgb(253,190,91),.39f+.22f*row);
                m.quad(p(paneStart,y0,z),p(paneEnd,y0,z),p(paneEnd,y0+.325f,z),p(paneStart,y0+.325f,z),warm,2);
            }
            for(float dx:{-.508f,-.169f,.169f,.508f})post(x+dx-.022f,x+dx+.022f,.186f,.024f,1.325f,2.50f,oak);
            post(x-.731f,x+.731f,.133f,.129f,1.112f,1.208f,cream);
            post(x-.744f,x+.744f,.136f,.147f,2.58f,2.69f,teal);
            post(x-.753f,x+.753f,.274f,.021f,2.62f,2.657f,gold);
            for(float dx:{-.435f,.435f})post(x+dx-.066f,x+dx+.066f,.127f,.09f,.946f,1.114f,dark);
        }
        rafter(-hx,3.13f,hx,3.13f,.18f,.103f,dark);
        for(float direction:{-1.f,1.f}){
            rafter(direction*(hx-.04f),3.12f,0,4.693f,.11f,.088f,cream);
            rafter(direction*1.34f,3.14f,direction*.31f,4.39f,.152f,.064f,pine);
            rafter(direction*2.78f,2.35f,direction*2.04f,3.106f,.156f,.08f,oak);
            rafter(direction*.63f,1.04f,0,.71f,.14f,.041f,gold);
        }
        // Enamel roundel with a brass horizon and the split wings of a letter.
        const auto dial=[&](float x,float y,float depth){return p(x,3.723f+y/rise,side*(hz+depth));};
        for(int k=0;k<32;++k){
            const float a=side*PI*k/16,b=side*PI*(k+1)/16;
            const auto rim=[&](float t,float radius,float depth){return dial(radius*std::cos(t),radius*std::sin(t),depth);};
            m.tri(dial(0,0,.265f),rim(a,.502f,.265f),rim(b,.502f,.265f),teal);
            m.quad(rim(a,.494f,.268f),rim(a,.559f,.272f),rim(b,.559f,.272f),rim(b,.494f,.268f),gold);
            m.quad(rim(a,.559f,.272f),rim(a,.559f,.08f),rim(b,.559f,.08f),rim(b,.559f,.272f),bronze);
        }
        for(float s:{-1.f,1.f}){
            timber(dial(0,-.049f,.294f),dial(s*.32f,.187f,.294f),.031f,chalk,0);
            timber(dial(0,-.202f,.294f),dial(s*.25f,-.125f,.294f),.019f,sea,2);
        }
        for(float s:{-1.f,1.f}){
            const float end=side*(halfRoof+.025f);
            timber(roof(s,.005f,end,.014f),roof(s,1,end,.014f),.093f,teal);
            timber(roof(s,.012f,end+side*.093f,.041f),roof(s,1,end+side*.093f,.041f),.022f,gold,0);
            for(int k=0;k<6;++k){
                const float u=.115f+k*.149f;
                timber(roof(s,u,side*(hz-.075f),-.10f),roof(s,u,side*(halfRoof+.018f),-.10f),.065f,oak);
            }
        }
        // Vertical sea-green cornice and copper rain chain anchors.
        const float eave=side*overhang;
        box(eave-.074f,eave+.074f,-halfRoof,halfRoof,3.113f,3.207f,teal,teal);
        box(eave-.081f,eave+.081f,-halfRoof,halfRoof,3.092f,3.118f,gold,bronze);
        for(float z:{-hz+.27f,hz-.27f}){
            timber(p(side*(hx+.09f),2.60f,z),p(eave,3.058f,z),.074f,oak);
            timber(p(side*(hx+.09f),3.052f,z),p(eave,3.052f,z),.083f,teal);
        }
    }
    box(-.128f,.128f,-halfRoof-.042f,halfRoof+.042f,4.757f,4.833f,teal,teal);
    box(-.076f,.076f,-halfRoof-.064f,halfRoof+.064f,4.819f,4.858f,gold,bronze);
    for(float z:{-halfRoof,halfRoof}){
        box(-.145f,.145f,z-.112f,z+.112f,4.761f,4.98f,gold,teal);
        box(-.071f,.071f,z-.063f,z+.063f,4.98f,5.115f,bronze,gold);
    }
    return m;
}

// Shared physical dimensions for the hull geometry and the light field.
struct HullCeilingBay{float edge,aft,fore,head;int windows;float railHalfSpan;};
inline constexpr std::array<HullCeilingBay,5> HullCeilingBays{{
    {8.5f,-29.1f,-16.72f,8.25f,3,1.28f}, {2.8f,-9.96f,-5.04f,5.34f,2,.73f},
    {11.f,-4.97f,13.96f,6.13f,5,1.28f}, {3.f,14.04f,19.96f,5.34f,2,.73f},
    {9.6f,20.04f,39.33f,6.35f,5,1.28f}
}};
inline constexpr float HullLampInset=.44f;
// A double-faced enamel keel plate on the fore hatch; no emissive pass.
// The shore-facing wings and stepped sea wall identify the two approaches.
inline void appendGangwayCrest105(Mesh& m,float planeZ,bool outside){
    const V enamel=rgb(39,59,76),seal=rgb(94,124,135),ivory=rgb(227,224,192),
            brass=rgb(184,137,84),wash=rgb(114,154,162),salt=rgb(172,184,179);
    const float nz=outside?1.f:-1.f;
    const auto p=[&](float x,float y,float layer){return V{x,y,planeZ+nz*layer};};
    const auto q=[&](float a,float y,float b,float h,V c,float l){
        const V lo=p(a,y,l),ro=p(b,y,l),rh=p(b,h,l),lh=p(a,h,l);
        if(outside)m.quad(lo,ro,rh,lh,c,18.f);else m.quad(ro,lo,lh,rh,c,18.f);
    };
    const auto t=[&](float ax,float ay,float bx,float by,float cx,float cy,V c,float l){
        if((bx-ax)*(cy-ay)<(by-ay)*(cx-ax)){std::swap(bx,cx);std::swap(by,cy);}
        const V a=p(ax,ay,l),b=p(bx,by,l),cc=p(cx,cy,l);
        if(outside)m.tri(a,b,cc,c,18.f);else m.tri(a,cc,b,c,18.f);
    };
    q(-1.47f,4.035f,1.47f,4.375f,seal,0.f);
    q(-1.435f,4.062f,1.435f,4.349f,enamel,.002f);
    q(-1.404f,4.074f,1.404f,4.086f,brass,.004f);
    q(-1.404f,4.327f,1.404f,4.337f,brass,.004f);
    t(-.57f,4.249f,0.f,4.306f,-.055f,4.171f,ivory,.005f);
    t(.57f,4.249f,0.f,4.306f,.055f,4.171f,ivory,.005f);
    q(-.47f,4.140f,.47f,4.159f,wash,.005f);
    q(-.33f,4.109f,.33f,4.122f,salt,.005f);
    for(float side:{-1.f,1.f}){
        const auto stripe=[&](float a,float b,float y,V c){
            const float x=side*a,xx=side*b;q(std::min(x,xx),y,std::max(x,xx),y+.021f,c,.005f);
        };
        if(outside){
            t(side*.67f,4.245f,side*1.14f,4.299f,side*1.30f,4.214f,ivory,.005f);
            t(side*.72f,4.179f,side*1.30f,4.214f,side*1.10f,4.164f,wash,.005f);
        }else{
            stripe(.70f,.99f,4.176f,salt);stripe(.79f,1.105f,4.208f,ivory);stripe(.90f,1.25f,4.242f,ivory);
        }
        stripe(1.31f,1.365f,4.179f,brass);stripe(1.31f,1.365f,4.266f,brass);
    }
}

inline void appendShipPressureHull(Mesh& mesh){
    const V shell=rgb(63,91,111),shadow=rgb(30,50,67),rib=rgb(111,141,147);
    const V copper=rgb(174,131,81),dark=rgb(23,37,54);
    const V mintLamp=rgb(127,219,205),amberLamp=rgb(237,187,104);
    const auto slab=[&](float x0,float x1,float z0,float z1,float low,float high,V face,V edge,float mat){
        const size_t old=mesh.vertices.size();
        shipDeckSlab(mesh,{x0,high,z0},{x0,high,z1},{x1,high,z1},{x1,high,z0},high-low,face,edge);
        for(size_t i=old;i<mesh.vertices.size();++i)mesh.vertices[i].material=mat;
    };
    const auto mirroredSlab=[&](float side,float inner,float outer,float a,float b,float low,float high,V face,V edge,float mat){
        const float x0=side>0?inner:-outer,x1=side>0?outer:-inner;
        slab(x0,x1,a,b,low,high,face,edge,mat);
    };
    const auto& bays=HullCeilingBays;
    for(size_t zone=0;zone<bays.size();++zone){
        const auto& bay=bays[zone];
        const float e=bay.edge,a=bay.aft,b=bay.fore,roof=bay.head;
        const float sill=zone==0?1.33f:1.08f,upper=zone==0?5.40f:3.83f;
        const float lip=e+.205f;
        slab(-lip,lip,a,b,roof,roof+.20f,shell,shadow,18.f);
        for(float side:{-1.f,1.f}){
            mirroredSlab(side,e-.055f,lip,a,b,-.49f,.21f,rib,shadow,18.f);
            mirroredSlab(side,e+.019f,lip,a,b,.19f,sill,shell,shadow,18.f);
            mirroredSlab(side,e+.019f,lip,a,b,upper,roof,shell,shadow,18.f);
            mirroredSlab(side,e-.018f,lip,a,b,sill-.11f,sill+.07f,rib,shadow,18.f);
            mirroredSlab(side,e-.012f,lip,a,b,upper-.045f,upper+.095f,rib,shadow,18.f);
            mirroredSlab(side,e-.029f,e+.016f,a+.08f,b-.08f,.39f,.431f,copper,copper,6.f);
        }
        for(int cross=0;cross<=bay.windows;++cross){
            const float depth=std::clamp(mix(a,b,static_cast<float>(cross)/static_cast<float>(bay.windows)),a+.12f,b-.12f);
            const float z0=depth-.106f,z1=depth+.106f;
            slab(-lip,lip,z0,z1,roof-.25f,roof+.045f,rib,shadow,18.f);
            for(float side:{-1.f,1.f}){
                mirroredSlab(side,e-.055f,lip,z0,z1,-.30f,roof+.05f,rib,shadow,18.f);
                const float wall=side*(e+.04f),inner=side*(e-.73f);
                mesh.quad({wall,upper-.06f,z0},{inner,upper+.51f,z0},
                          {inner,upper+.51f,z1},{wall,upper-.06f,z1},shadow,18.f);
                mirroredSlab(side,e-.062f,e+.006f,z0+.009f,z1-.009f,sill-.49f,sill-.28f,
                             dark,dark,6.f);
                const float port=side*(e-.067f);
                mesh.quad({port,sill-.43f,z0+.05f},{port,sill-.43f,z1-.045f},
                          {port,sill-.36f,z1-.045f},{port,sill-.36f,z0+.05f},amberLamp,2.f);
            }
        }
        const float strip=bay.railHalfSpan;
        for(float side:{-1.f,1.f}){
            const float x=side*strip;
            slab(x-.14f,x+.14f,a+.21f,b-.21f,roof-.16f,roof-.045f,rib,shadow,18.f);
            for(int window=0;window<bay.windows;++window){
                const float z0=mix(a,b,static_cast<float>(window)/static_cast<float>(bay.windows))+HullLampInset;
                const float z1=mix(a,b,static_cast<float>(window+1)/static_cast<float>(bay.windows))-HullLampInset;
                mesh.quad({x-.053f,roof-.164f,z0},{x+.053f,roof-.164f,z0},
                          {x+.053f,roof-.164f,z1},{x-.053f,roof-.164f,z1},mintLamp,2.f);
            }
        }
    }
    for(float side:{-1.f,1.f}){
        mirroredSlab(side,2.83f,8.54f,-10.22f,-4.78f,-1.34f,-1.08f,shadow,dark,18.f);
        mirroredSlab(side,8.30f,8.67f,-10.31f,-4.73f,-1.77f,.14f,shell,shadow,18.f);
        mirroredSlab(side,2.81f,8.58f,-10.31f,-10.04f,-1.51f,-.19f,rib,shadow,18.f);
        mirroredSlab(side,2.81f,8.58f,-5.11f,-4.75f,-1.51f,-.19f,rib,shadow,18.f);
        for(float railX:{3.05f,4.63f,7.86f})
            mirroredSlab(side,railX-.11f,railX+.11f,-10.25f,-4.81f,-1.46f,-.72f,shell,dark,18.f);
        for(float z:{-9.96f,-8.49f,-6.99f,-5.48f}){
            mirroredSlab(side,2.86f,8.59f,z-.096f,z+.096f,-1.36f,-.44f,rib,shadow,18.f);
            for(float tubeX:{3.55f,3.94f,4.31f}){
                const float x=side*tubeX;
                slab(x-.087f,x+.087f,z-.17f,z+.17f,-.78f,-.60f,rib,shadow,18.f);
            }
        }
        const auto pipe=[&](V from,V to,float radius,V paint){
            constexpr int sides=10;
            static const auto circle=[]{
                std::array<std::array<float,2>,sides> points{};
                for(int k=0;k<sides;++k){
                    const float phase=static_cast<float>(k)*2.f*PI/static_cast<float>(sides);
                    points[k]={std::cos(phase),std::sin(phase)};
                }
                return points;
            }();
            const V axis=unit(to-from);
            const V u=unit(cross(axis,std::abs(axis.y)>.8f?V{0,0,1}:V{0,1,0}));
            const V v=cross(u,axis);
            const V first=u*radius;
            V p=first;
            for(int i=1;i<sides;++i){
                const V q=(u*circle[i][0]+v*circle[i][1])*radius;
                mesh.quad(from+p,from+q,to+q,to+p,paint,18.f);
                p=q;
            }
            mesh.quad(from+p,from+first,to+first,to+p,paint,18.f);
        };
        pipe({side*3.55f,-.64f,-10.23f},{side*3.55f,-.64f,-4.80f},.085f,copper);
        pipe({side*3.94f,-.68f,-10.23f},{side*3.94f,-.68f,-4.80f},.095f,rib);
        pipe({side*4.31f,-.63f,-10.23f},{side*4.31f,-.63f,-4.80f},.078f,shell);
        for(float post:{5.25f,7.55f}){
            mirroredSlab(side,post-.13f,post+.13f,-10.25f,-4.83f,-.31f,-.045f,rib,shadow,18.f);
        }
        if(side>0){
            for(float attachment:{5.22f,7.58f}){
                const V a0{attachment,-.96f,-10.18f},a1{attachment,-.96f,-5.01f};
                pipe(a0,a1,.089f,rib);
                pipe(a0,a1+V{0,.78f,0},.067f,copper);
                pipe(a1,a0+V{0,.78f,0},.067f,copper);
            }
        }

        // The power room hardware occupies the deck shoulders on the far side
        // of the existing reactor console, outside the narrow access lane.
        const float in=3.15f,outerCabinet=8.26f;
        const V panelSteel=rgb(77,104,120),weatherSeal=rgb(35,58,69);
        mirroredSlab(side,outerCabinet-.03f,11.19f,13.88f,14.15f,-.46f,6.13f,panelSteel,shadow,18.f);
        mirroredSlab(side,in+.21f,outerCabinet-.05f,13.88f,14.14f,4.51f,6.13f,panelSteel,shadow,18.f);
        mirroredSlab(side,outerCabinet+.18f,11.02f,13.78f,13.94f,.51f,2.76f,weatherSeal,shadow,18.f);
        mirroredSlab(side,outerCabinet+.27f,10.95f,13.73f,13.80f,.75f,2.45f,dark,shadow,18.f);
        for(float ribY:{.90f,1.19f,1.48f,1.77f,2.06f,2.35f})
            mirroredSlab(side,outerCabinet+.32f,10.90f,13.68f,13.77f,ribY,ribY+.078f,rib,shadow,18.f);
        mirroredSlab(side,outerCabinet+.31f,10.90f,13.76f,13.91f,3.05f,3.14f,copper,shadow,18.f);
        mirroredSlab(side,outerCabinet+.18f,11.01f,13.72f,13.96f,5.26f,5.42f,rib,shadow,18.f);
        for(float marker:{8.60f,9.27f,9.94f,10.61f}){
            const float x=side*marker;
            mesh.quad({x-.122f,3.34f,13.716f},{x+.122f,3.34f,13.716f},
                      {x+.122f,3.38f,13.716f},{x-.122f,3.38f,13.716f},mintLamp,19.f);
        }
        const float trackX=side*(in+.17f);
        mesh.quad({trackX-.045f,.65f,14.09f},{trackX+.045f,.65f,14.09f},
                  {trackX+.045f,3.90f,14.09f},{trackX-.045f,3.90f,14.09f},mintLamp,19.f);
        const float conduitX=side*(in+.36f);
        pipe({conduitX,3.92f,14.19f},{conduitX,4.11f,16.66f},.073f,copper);

        // A removable harness cover at each side of the narrow power throat.
        // The cover, clips, conduit and fasteners sit outside the walking lane.
        const V servicePaint=rgb(91,119,131),gasket=rgb(28,43,55);
        for(float panelZ:{15.52f,18.30f}){
            const float trunk=side*3.056f;
            mirroredSlab(side,2.985f,3.073f,panelZ-.78f,panelZ+.77f,4.02f,4.84f,gasket,shadow,18.f);
            mirroredSlab(side,2.944f,3.015f,panelZ-.70f,panelZ+.70f,4.11f,4.74f,servicePaint,shadow,18.f);
            for(float zz:{panelZ-.58f,panelZ+.58f}){
                for(float yy:{4.19f,4.65f})
                    pipe({side*2.925f,yy,zz},{side*2.958f,yy,zz},.035f,rib);
            }
            for(float slot:{-.25f,0.f,.25f})
                mirroredSlab(side,2.932f,2.952f,panelZ+slot-.062f,panelZ+slot+.062f,
                             4.26f,4.55f,gasket,shadow,18.f);
            pipe({trunk,4.82f,panelZ-.81f},{trunk,4.82f,panelZ+.81f},.072f,copper);
            for(float brace:{-.54f,.54f})
                mirroredSlab(side,2.959f,3.108f,panelZ+brace-.047f,panelZ+brace+.047f,
                             4.74f,4.91f,rib,shadow,18.f);
        }
        const V enamel=rgb(128,149,156),heatShield=rgb(169,137,93),ceramic=rgb(177,181,147);
        mirroredSlab(side,in,outerCabinet,13.91f,17.14f,-.92f,.14f,shell,shadow,18.f);
        mirroredSlab(side,in+.12f,outerCabinet-.14f,14.05f,17.05f,.14f,.29f,rib,shadow,18.f);
        mirroredSlab(side,in+.19f,outerCabinet-.08f,16.92f,17.20f,.22f,4.43f,shell,shadow,18.f);
        mirroredSlab(side,in+.07f,outerCabinet-.04f,14.14f,17.21f,4.39f,4.59f,shadow,dark,18.f);
        mirroredSlab(side,in+.07f,in+.26f,14.16f,17.16f,.16f,4.62f,rib,shadow,18.f);
        mirroredSlab(side,outerCabinet-.20f,outerCabinet,14.15f,17.21f,.18f,4.60f,rib,shadow,18.f);
        for(float center:{4.15f,5.80f,7.39f}){
            const float x=side*center;
            const float z=15.36f;
            mirroredSlab(side,center-.69f,center+.69f,14.40f,16.24f,.26f,.47f,enamel,shadow,18.f);
            pipe({x,.43f,z},{x,3.39f,z},.51f,enamel);
            pipe({x,.56f,z},{x,.84f,z},.575f,heatShield);
            pipe({x,2.69f,z},{x,3.01f,z},.574f,heatShield);
            pipe({x,3.36f,z},{x,3.67f,z},.43f,ceramic);
            pipe({x,3.67f,z},{x,4.09f,z},.17f,rib);
            pipe({x,4.08f,z},{x,4.08f,16.68f},.17f,copper);
            mirroredSlab(side,center-.52f,center+.52f,14.68f,14.80f,.97f,2.42f,shadow,dark,18.f);
            // Louvers, fasteners and the inspection frame sit behind the walkable throat.
            for(int vane=0;vane<7;++vane){
                const float y=.99f+.205f*static_cast<float>(vane);
                mesh.quad({x-.43f,y,14.60f},{x+.43f,y,14.60f},
                          {x+.43f,y+.088f,14.72f},{x-.43f,y+.088f,14.72f},enamel,18.f);
                mesh.quad({x-.43f,y-.032f,14.60f},{x+.43f,y-.032f,14.60f},
                          {x+.43f,y,14.60f},{x-.43f,y,14.60f},rib,18.f);
            }
            for(float edge:{center-.50f,center+.50f}){
                mirroredSlab(side,edge-.056f,edge+.056f,14.55f,14.73f,.82f,2.61f,
                             enamel,shadow,18.f);
                for(float anchor:{.94f,2.46f}){
                    const V bolt{side*edge,anchor,14.54f};
                    pipe(bolt,bolt+V{0,0,.06f},.044f,heatShield);
                }
            }
            for(float band:{.87f,2.52f})
                mirroredSlab(side,center-.49f,center+.49f,14.57f,14.75f,band,band+.067f,
                             heatShield,shadow,18.f);
            mirroredSlab(side,center-.30f,center+.30f,14.53f,14.78f,2.63f,2.86f,
                         weatherSeal,shadow,18.f);
            const float gaugeZ=14.518f;
            for(int segment=-2;segment<=2;++segment){
                const float lampX=x+static_cast<float>(segment)*.095f;
                mesh.quad({lampX-.026f,2.71f,gaugeZ},{lampX+.026f,2.71f,gaugeZ},
                          {lampX+.026f,2.78f,gaugeZ},{lampX-.026f,2.78f,gaugeZ},mintLamp,19.f);
            }
        }
        pipe({side*3.47f,4.08f,16.68f},{side*7.85f,4.08f,16.68f},.205f,heatShield);
        mirroredSlab(side,in+.25f,outerCabinet-.19f,14.05f,14.14f,4.12f,4.29f,enamel,shadow,18.f);
        const float lightX=side*5.56f;
        mirroredSlab(side,4.20f,6.92f,14.02f,14.22f,4.00f,4.21f,weatherSeal,shadow,18.f);
        for(int segment=-1;segment<=1;++segment){
            const float panelX=lightX+static_cast<float>(segment)*.83f;
            mesh.quad({panelX-.37f,4.064f,14.012f},{panelX+.37f,4.064f,14.012f},
                      {panelX+.37f,4.132f,14.012f},{panelX-.37f,4.132f,14.012f},mintLamp,19.f);
        }
    }
    const float head=FlightForeHatchZ,portal=GangwayHalfWidth+.095f,beam=3.98f;
    const V glassRib=rgb(131,160,162),lining=rgb(56,80,102),rimTint=rgb(190,147,88);
    slab(-9.79f,9.79f,head-.16f,head+.009f,5.72f,6.32f,shell,shadow,18.f);
    slab(-9.79f,9.79f,head-.34f,head-.109f,4.39f,4.73f,rib,shadow,18.f);
    slab(-portal-.20f,portal+.20f,head-.46f,head+.018f,beam,5.92f,glassRib,shadow,18.f);
    appendGangwayCrest105(mesh,head-.465f,false);
    for(float side:{-1.f,1.f}){
        mirroredSlab(side,portal,9.77f,head-.33f,head+.013f,-.55f,1.02f,lining,shadow,18.f);
        mirroredSlab(side,portal,portal+.24f,head-.48f,head+.017f,-.44f,beam,glassRib,shadow,18.f);
        mirroredSlab(side,9.26f,9.81f,head-.40f,head+.018f,.92f,6.31f,lining,shadow,18.f);
        mirroredSlab(side,portal+.24f,9.27f,head-.29f,head-.045f,.92f,1.14f,glassRib,shadow,18.f);
        mirroredSlab(side,portal+.255f,9.25f,head-.325f,head-.288f,1.135f,1.188f,rimTint,shadow,18.f);
        for(float mullion:{3.57f,6.96f}){
            mirroredSlab(side,mullion-.084f,mullion+.084f,head-.33f,head-.065f,1.07f,4.45f,glassRib,shadow,18.f);
            mirroredSlab(side,mullion-.15f,mullion+.15f,head-.41f,head-.045f,1.056f,1.31f,rimTint,lining,18.f);
        }
        mirroredSlab(side,3.10f,9.77f,19.83f,20.018f,-.48f,6.33f,lining,shadow,18.f);
        mirroredSlab(side,3.12f,9.77f,19.81f,20.042f,4.79f,5.10f,glassRib,shadow,18.f);
        mirroredSlab(side,3.09f,3.39f,19.82f,20.13f,-.42f,6.33f,glassRib,shadow,18.f);
        for(float depth:{21.10f,24.55f,28.34f,32.20f,35.93f}){
            mirroredSlab(side,9.58f,9.76f,depth-.32f,depth+.32f,1.16f,5.24f,glassRib,shadow,18.f);
            const float edgeX=side*9.571f;
            for(float yy:{1.44f,1.64f,1.84f})
                mesh.quad({edgeX,yy,depth-.20f},{edgeX,yy,depth+.20f},
                          {edgeX,yy+.044f,depth+.20f},{edgeX,yy+.044f,depth-.20f},mintLamp,19.f);
        }
        const float guide=side*.46f;
        mesh.quad({guide-.04f,.023f,18.1f},{guide-.04f,.023f,23.4f},
                  {guide+.04f,.023f,23.4f},{guide+.04f,.023f,18.1f},mintLamp,19.f);
        const float signalX=side*(portal+.249f);
        mesh.quad({signalX,1.04f,head-.485f},{signalX+side*.085f,1.04f,head-.485f},
                  {signalX+side*.085f,3.53f,head-.485f},{signalX,3.53f,head-.485f},mintLamp,21.f);
    }
    const auto& recorder=flightStops()[10];
    const float cx=recorder.x,cz=recorder.z;
    const V panelMark=rgb(221,175,96);
    // A low brass-edged conduit leaves the reactor service pad to port.
    // Leave the moving door sill clear. Pick up the existing +.46 deck
    // light on the far side and turn to starboard only inside the bridge.
    const auto& powerStop=flightStops()[9];
    const float padZ=powerStop.z-2.32f;
    const auto serviceTrack=[&](float ax,float az,float bx,float bz,float lampMaterial){
        const V trackStart{ax,.018f,az},trackEnd{bx,.018f,bz};
        const V trackSide=unit(V{bz-az,0,ax-bx});
        const V flange=trackSide*.105f;
        shipDeckSlab(mesh,trackStart-flange,trackEnd-flange,trackEnd+flange,trackStart+flange,
                     .037f,shadow,rib);
        const int trackCount=std::max(1,int(std::ceil(horizontal(trackStart,trackEnd)/.79f)));
        for(int k=0;k<trackCount;++k){
            const V startCap=mix(trackStart,trackEnd,(float(k)+.055f)/float(trackCount));
            const V endCap=mix(trackStart,trackEnd,(float(k)+.945f)/float(trackCount));
            const V raised{0,.006f,0},lens=trackSide*.046f;
            mesh.quad(startCap-lens+raised,endCap-lens+raised,endCap+lens+raised,startCap+lens+raised,
                      mintLamp,lampMaterial);
            const V join=mix(trackStart,trackEnd,float(k)/float(trackCount))+V{0,.011f,0};
            const V tongue=unit(trackEnd-trackStart)*.022f;
            shipDeckSlab(mesh,join-flange-tongue,join-flange+tongue,join+flange+tongue,
                         join+flange-tongue,.021f,copper,shadow);
        }
    };
    serviceTrack(powerStop.x,padZ,.575f,padZ,19.f);
    serviceTrack(.46f,padZ-.105f,.46f,15.89f,19.f);
    serviceTrack(.57f,23.39f,cx-.61f,cz-1.80f,20.f);
    serviceTrack(cx-.61f,cz-1.69f,cx-.61f,cz-.55f,20.f);
    for(float side:{-1.f,1.f}){
        const float edgeX=cx+side*1.04f;
        mesh.quad({edgeX-.021f,.027f,cz-.69f},{edgeX-.021f,.027f,cz+.72f},
                  {edgeX+.021f,.027f,cz+.72f},{edgeX+.021f,.027f,cz-.69f},panelMark,20.f);
    }
    mesh.quad({cx+.98f,.027f,cz+.56f},{cx+.98f,.027f,cz+.674f},
              {9.59f,.027f,cz+.674f},{9.59f,.027f,cz+.56f},panelMark,20.f);
    for(int clampIndex=0;clampIndex<5;++clampIndex){
        const float at=mix(cx+1.26f,9.42f,static_cast<float>(clampIndex)/4.f);
        slab(at-.085f,at+.085f,cz+.483f,cz+.756f,.006f,.047f,rib,shadow,18.f);
    }
    const float stern=-29.16f;
    slab(-8.70f,8.70f,stern-.19f,stern,-.55f,1.43f,shell,shadow,18.f);
    slab(-8.70f,8.70f,stern-.19f,stern,5.48f,8.30f,shell,shadow,18.f);
    for(float x:{-8.61f,-5.16f,-1.72f,1.72f,5.16f,8.61f}){
        slab(x-.11f,x+.11f,stern-.21f,stern+.013f,1.39f,5.49f,rib,shadow,18.f);
        slab(x-.17f,x+.17f,stern-.22f,stern+.032f,1.22f,1.53f,copper,shadow,18.f);
    }
    slab(-8.70f,8.70f,stern-.20f,stern+.034f,1.36f,1.54f,rib,shadow,18.f);
    slab(-8.70f,8.70f,stern-.20f,stern+.034f,5.37f,5.54f,rib,shadow,18.f);
}

inline Mesh makeShipForeShutter(){
    Mesh mesh;
    const float z=FlightForeHatchZ-.13f;
    const V panel=rgb(48,65,87),support=rgb(84,110,131),edge=rgb(32,49,65);
    for(float side:{-1.f,1.f}){
        const size_t start=mesh.vertices.size();
        const float x0=side<0?-GangwayHalfWidth:0.f,x1=side<0?0.f:GangwayHalfWidth;
        shipDeckSlab(mesh,{x0,3.99f,z-.07f},{x0,3.99f,z+.10f},{x1,3.99f,z+.10f},
            {x1,3.99f,z-.07f},3.94f,panel,edge);
        for(float y:{.55f,1.14f,2.91f,3.48f}){
            const float inset=.12f;
            mesh.quad({x0+inset,y,z-.074f},{x1-inset,y,z-.074f},{x1-inset,y+.121f,z-.074f},
                      {x0+inset,y+.121f,z-.074f},support);
        }
        for(size_t i=start;i<mesh.vertices.size();++i){
            mesh.vertices[i].material=22.f;
            mesh.vertices[i].v=side;
        }
        const float x=side*.088f;
        const V signal=rgb(246,171,96);
        mesh.quad({x0<0?x:-.002f,1.22f,z-.079f},{x0<0?.002f:x,1.22f,z-.079f},
                  {x0<0?.002f:x,2.71f,z-.079f},{x0<0?x:-.002f,2.71f,z-.079f},signal,23.f);
        for(size_t i=mesh.vertices.size()-6;i<mesh.vertices.size();++i)mesh.vertices[i].v=side;
    }
    return mesh;
}

// Yuxiang's navigational rose, twin ribs and clerestory. The immutable
// assembly shares the same local frame as the ceiling, including at berth.
inline Mesh makeBridgeMeridian(){
    Mesh roseHull;
    const auto& chartBay=HullCeilingBays.back();
    const float framePitch=(chartBay.fore-chartBay.aft)/static_cast<float>(chartBay.windows);
    const float meridianZ=chartBay.aft+2.29f*framePitch;
    constexpr float circleAngle=6.28318530718f;
    // Lower the recessed hub below the existing 25 cm crossmembers.
    const float deckHead=chartBay.head-.267f;
    roseHull.vertices.reserve(22500);
    const V blueBlack{.032f,.063f,.111f},enamel{.066f,.153f,.214f},steelBlue{.206f,.344f,.413f};
    const V bronzeMetal{.56f,.288f,.112f},champagne{.91f,.677f,.361f},creamLight{1.f,.724f,.327f};
    const V arcLight{.207f,.826f,.904f},paleLight{.727f,.973f,1.f},mutedBlue{.126f,.416f,.529f};
    const auto polar=[&](float az,float radius,float drop)->V{
        return V{std::sin(az)*radius,deckHead-drop,meridianZ+std::cos(az)*radius};
    };
    // Meridian profiles run from outside to inside when viewed from below.
    const auto band=[&](float r0,float h0,float r1,float h1,V pigment,float surface,
                        float startAz,float sweep,int pieces){
        V leftPt=polar(startAz,r0,h0),rightPt=polar(startAz,r1,h1);
        for(int ix=1;ix<=pieces;++ix){
            const float az=startAz+sweep*static_cast<float>(ix)/static_cast<float>(pieces);
            const V leftNext=polar(az,r0,h0),rightNext=polar(az,r1,h1);
            roseHull.quad(leftPt,leftNext,rightNext,rightPt,pigment,surface);
            leftPt=leftNext;rightPt=rightNext;
        }
    };
    const auto ring=[&](float r0,float h0,float r1,float h1,V pigment,float surface=0.f){
        band(r0,h0,r1,h1,pigment,surface,0.f,circleAngle,96);
    };
    // Shadow recess, flared keel flange and a segmented light well.
    ring(2.79f,-.318f,2.79f,.205f,blueBlack);
    ring(2.79f,.205f,2.71f,.259f,steelBlue);
    ring(2.71f,.259f,2.62f,.259f,bronzeMetal);
    ring(2.62f,.259f,2.62f,.395f,enamel);
    ring(2.62f,.395f,2.56f,.428f,champagne);
    ring(2.56f,.428f,2.29f,.428f,blueBlack);
    ring(2.29f,.428f,2.24f,.374f,bronzeMetal);
    ring(2.24f,.374f,2.24f,.226f,steelBlue);
    ring(2.24f,.226f,1.98f,.226f,enamel);
    ring(1.98f,.226f,1.95f,.245f,champagne);
    ring(1.95f,.245f,.57f,.245f,blueBlack);
    ring(1.82f,.252f,1.795f,.252f,mutedBlue,2.f);
    ring(1.26f,.252f,1.235f,.252f,bronzeMetal);
    ring(.86f,.254f,.828f,.254f,champagne);
    for(int sectorIx=0;sectorIx<12;++sectorIx){
        const float az=circleAngle*static_cast<float>(sectorIx)/12.f;
        const bool major=sectorIx%3==0;
        const V strobe=major?creamLight:arcLight;
        band(2.627f,.294f,2.627f,.357f,strobe,2.f,az+.066f,circleAngle/12.f-.132f,8);
        band(2.534f,.439f,2.366f,.439f,enamel,0.f,az+.048f,circleAngle/12.f-.096f,8);
        band(2.208f,.236f,2.097f,.236f,strobe,2.f,az+.037f,circleAngle/12.f-.074f,8);
        // Cast bronze cleats linking the outer drum to the ceiling.
        const float halfWidth=major?.054f:.029f;
        const float lAz=az-halfWidth,rAz=az+halfWidth;
        const V a0=polar(lAz,2.865f,-.307f),a1=polar(rAz,2.865f,-.307f);
        const V b0=polar(lAz,2.784f,.37f),b1=polar(rAz,2.784f,.37f);
        const V c0=polar(lAz,2.327f,.473f),c1=polar(rAz,2.327f,.473f);
        const V d0=polar(lAz,2.327f,-.307f),d1=polar(rAz,2.327f,-.307f);
        roseHull.quad(a0,a1,b1,b0,steelBlue);
        roseHull.quad(b0,b1,c1,c0,major?champagne:bronzeMetal);
        roseHull.quad(a0,b0,c0,d0,enamel);roseHull.quad(a1,d1,c1,b1,enamel);
        roseHull.quad(c0,c1,d1,d0,bronzeMetal);
        for(int tickIx=0;tickIx<5;++tickIx){
            const float tickAz=az+circleAngle*static_cast<float>(tickIx)/60.f;
            const float tickWidth=tickIx==0?.017f:.008f;
            band(2.005f,.262f,tickIx==0?1.831f:1.928f,.262f,
                 tickIx==0?creamLight:steelBlue,tickIx==0?2.f:0.f,tickAz-tickWidth,2.f*tickWidth,1);
        }
    }
    // Eight bevelled compass needles. The long amber point faces the bow.
    for(int rayIx=0;rayIx<8;++rayIx){
        const float az=circleAngle*static_cast<float>(rayIx)/8.f;
        const float runOut=rayIx==0?1.918f:rayIx%2==0?1.737f:1.129f;
        const V rayTip=polar(az,runOut,.281f),ridge=polar(az,.52f,.438f);
        const V lWing=polar(az-.263f,.639f,.285f),rWing=polar(az+.263f,.639f,.285f);
        roseHull.tri(rayTip,rWing,ridge,rayIx==0?creamLight:rayIx%2==0?paleLight:steelBlue,rayIx%2==0?2.f:0.f);
        roseHull.tri(rayTip,ridge,lWing,rayIx==0?bronzeMetal:mutedBlue);
        roseHull.tri(lWing,ridge,rWing,enamel);
    }
    // Collared spindle and a faceted convex lamp.
    ring(.606f,.238f,.606f,.461f,bronzeMetal);
    ring(.606f,.461f,.544f,.508f,champagne);
    ring(.544f,.508f,.48f,.508f,blueBlack);
    ring(.48f,.508f,.48f,.618f,enamel);
    ring(.48f,.618f,.407f,.642f,creamLight,2.f);
    ring(.407f,.642f,.382f,.671f,bronzeMetal);
    // Back the gaps between the round collar and the 16 flat lens edges.
    // The lens apothem is .382 * cos(pi / 16) = .37466 m.
    ring(.382f,.671f,.370f,.671f,blueBlack);
    for(int faceIx=0;faceIx<16;++faceIx){
        const float az=circleAngle*static_cast<float>(faceIx)/16.f;
        const float endAz=az+circleAngle/16.f;
        roseHull.quad(polar(az,.382f,.671f),polar(endAz,.382f,.671f),polar(endAz,.186f,.808f),
                      polar(az,.186f,.808f),faceIx%2==0?arcLight:mutedBlue,2.f);
        roseHull.tri(polar(az,.186f,.808f),polar(endAz,.186f,.808f),polar(0.f,0.f,.842f),paleLight,2.f);
    }
    // An outer return joins the compass to the overhead tracks instead of
    // letting the cyan rails protrude through the face and graduations.
    ring(2.79f,-.315f,2.967f,-.037f,blueBlack);
    ring(2.967f,-.037f,2.937f,.029f,bronzeMetal);
    ring(2.937f,.029f,2.782f,.029f,enamel);
    ring(2.925f,.037f,2.891f,.037f,mutedBlue,2.f);

    // Rib feet align exactly with the existing bridge window mullions.
    // Two curved box girders meet the drum tangentially. Each has a recessed
    // conduit, a brass shoe and a tapered ivory light between enamel flanges.
    for(int ribIndex=2;ribIndex<=3;++ribIndex){
        const float mullionZ=chartBay.aft+framePitch*static_cast<float>(ribIndex);
        const float spanToHub=mullionZ-meridianZ;
        const float joinX=std::sqrt(2.775f*2.775f-spanToHub*spanToHub);
        for(float ribSign:{-1.f,1.f}){
            const auto ribPoint=[&](float t,float lateral,float relief)->V{
                const float bend=t*t*t*t;
                const float reach=joinX+(chartBay.edge-joinX)*t;
                const float falling=.47f+.145f*t+1.016f*bend;
                const float halfSpan=.216f+.144f*bend+.112f*(1.f-t)*(1.f-t);
                return {ribSign*reach,chartBay.head-falling-relief,mullionZ+halfSpan*lateral};
            };
            const auto rim=[&](float startT,float endT,float sideA,float sideB,
                               float depthA,float depthB,V finish,float surface,int cuts){
                for(int ribStep=0;ribStep<cuts;++ribStep){
                    const float ta=startT+(endT-startT)*static_cast<float>(ribStep)/static_cast<float>(cuts);
                    const float tb=startT+(endT-startT)*static_cast<float>(ribStep+1)/static_cast<float>(cuts);
                    const V u0=ribPoint(ta,sideA,depthA),u1=ribPoint(tb,sideA,depthA);
                    const V v0=ribPoint(ta,sideB,depthB),v1=ribPoint(tb,sideB,depthB);
                    if(ribSign>0.f)roseHull.quad(u0,u1,v1,v0,finish,surface);
                    else roseHull.quad(v0,v1,u1,u0,finish,surface);
                }
            };
            rim(0.f,1.f,-1.f,-1.f,-.34f,-.062f,enamel,0.f,24);
            rim(0.f,1.f,-1.f,-.76f,-.062f,.003f,steelBlue,0.f,24);
            rim(0.f,1.f,-.76f,.76f,.003f,.003f,blueBlack,0.f,24);
            rim(0.f,1.f,.76f,1.f,.003f,-.062f,bronzeMetal,0.f,24);
            rim(0.f,1.f,1.f,1.f,-.062f,-.34f,enamel,0.f,24);
            rim(0.f,1.f,1.f,-1.f,-.34f,-.34f,blueBlack,0.f,24);
            for(float railSide:{-1.f,1.f}){
                const float lipCentre=.635f*railSide;
                rim(.047f,.964f,lipCentre-.054f,lipCentre+.054f,.015f,.015f,champagne,0.f,24);
            }
            rim(.092f,.48f,-.204f,.204f,.021f,.021f,mutedBlue,2.f,12);
            rim(.50f,.807f,-.204f,.204f,.021f,.021f,arcLight,2.f,12);
            rim(.829f,.914f,-.204f,.204f,.026f,.026f,creamLight,2.f,8);
            for(float splice:{.088f,.49f,.818f,.945f}){
                rim(splice-.009f,splice+.009f,-.95f,.95f,.036f,.036f,bronzeMetal,0.f,2);
            }
            // A chamfered shoe seats the curving member on the port frame.
            const float toe=ribSign*(chartBay.edge-.115f);
            const float heel=ribSign*(chartBay.edge-.61f);
            const float bottom=chartBay.head-1.836f;
            const V rootA{heel,bottom+.54f,mullionZ-.335f};
            const V rootB{heel,bottom+.54f,mullionZ+.335f};
            const V toeA{toe,bottom,mullionZ-.27f},toeB{toe,bottom,mullionZ+.27f};
            const V topA{toe,bottom+.86f,mullionZ-.335f},topB{toe,bottom+.86f,mullionZ+.335f};
            roseHull.quad(rootA,rootB,toeB,toeA,steelBlue);
            roseHull.tri(rootA,toeA,topA,enamel);
            roseHull.tri(rootB,topB,toeB,enamel);
            roseHull.quad(topA,topB,rootB,rootA,blueBlack);
        }
    }
    return roseHull;
}

// A gimballed light guide at each pulse centre. Both share a single static
// vertex buffer. Only the inset lens materials change during the encounter.
inline Mesh makeBridgeGuides(){
    Mesh guides;
    guides.vertices.reserve(2700);
    const V guideFrame=rgb(63,91,108),guideFoot=rgb(31,50,63);
    const V guideCopper=rgb(180,135,79),guideRim=rgb(150,177,176);
    for(int guideIndex=0;guideIndex<2;++guideIndex){
        const V at=bridgeLamp(guideIndex);
        const float out=guideIndex?1.f:-1.f;
        const float lensMat=guideIndex?90.f:89.f;
        // x is relative output. y separates the return circuit from the
        // capture prism, so the circuit closes only on a successful pulse.
        const V prism{1.f,0,0},returnStrip{.72f,1,0};
        const auto seat=[&](float x0,float x1,float z0,float z1,float low,float high,V top,V wall){
            shipDeckSlab(guides,at+V{x0,high,z0},at+V{x0,high,z1},
                        at+V{x1,high,z1},at+V{x1,high,z0},high-low,top,wall);
        };
        // Route the feed away from the arena to the nearest hull rib.
        const float guideEnd=9.58f-std::abs(at.x);
        seat(std::min(.31f*out,guideEnd*out),std::max(.31f*out,guideEnd*out),
             -.102f,.102f,-.024f,.018f,guideFoot,guideFrame);
        for(int joint=0;joint<4;++joint){
            const float x0=out*mix(.52f,guideEnd,float(joint)*.25f);
            const float x1=out*mix(.52f,guideEnd,(float(joint)+.94f)*.25f);
            const float lo=std::min(x0,x1),hi=std::max(x0,x1);
            guides.quad(at+V{lo,.024f,-.047f},at+V{lo,.024f,.047f},
                        at+V{hi,.024f,.047f},at+V{hi,.024f,-.047f},returnStrip,lensMat);
            seat(x0-.026f,x0+.026f,-.117f,.117f,.012f,.039f,guideCopper,guideFrame);
        }
        // Turned base, pinched waist and a cut-glass double cone. Its widest
        // section is centred on the same 1.45 m point as the pulse burst.
        constexpr int facets=10;
        std::array<V,facets> spoke{};
        for(int n=0;n<facets;++n){
            const float angle=(float(n)+.5f)*(2.f*PI/float(facets));
            spoke[n]={std::cos(angle),0,std::sin(angle)};
        }
        const auto drum=[&](float y0,float y1,float r0,float r1,V finish,float material=0.f){
            const V below=at+V{0,y0,0},above=at+V{0,y1,0};
            for(int n=0;n<facets;++n){
                const V u=spoke[n],v=spoke[(n+1)%facets];
                guides.quad(below+u*r0,above+u*r1,above+v*r1,below+v*r0,finish,material);
            }
        };
        drum(-.022f,.071f,.57f,.53f,guideFoot);
        drum(.071f,.094f,.53f,.456f,guideCopper);
        drum(.094f,.104f,.456f,.343f,returnStrip,lensMat);
        drum(.104f,.217f,.343f,.255f,guideFrame);
        drum(.217f,.273f,.255f,.237f,guideRim);
        drum(.273f,.89f,.237f,.136f,guideFoot);
        drum(.89f,.967f,.136f,.195f,guideCopper);
        drum(.967f,1.105f,.195f,.124f,guideFrame);
        drum(1.105f,1.45f,.124f,.274f,prism,lensMat);
        drum(1.45f,1.795f,.274f,.124f,prism,lensMat);
        drum(1.795f,1.86f,.124f,.151f,guideCopper);
        // A brass-rimmed fork carries the top bearing. The air gaps on both
        // sides of the prism keep the player's silhouette legible in combat.
        for(float side:{-1.f,1.f}){
            const float postX=side*.444f;
            seat(postX-.069f,postX+.069f,-.105f,.105f,.05f,.205f,guideCopper,guideFoot);
            seat(postX-.047f,postX+.047f,-.069f,.069f,.198f,1.971f,guideRim,guideFrame);
            seat(postX-.073f,postX+.073f,-.096f,.096f,1.364f,1.536f,guideCopper,guideRim);
            for(float face:{-1.f,1.f}){
                const float z=face*.073f;
                guides.quad(at+V{postX-.029f,.307f,z},at+V{postX+.029f,.307f,z},
                            at+V{postX+.029f,1.292f,z},at+V{postX-.029f,1.292f,z},returnStrip,lensMat);
            }
        }
        seat(-.516f,.516f,-.121f,.121f,1.836f,1.939f,guideCopper,guideFrame);
        seat(-.17f,.17f,-.154f,.154f,1.839f,1.992f,guideRim,guideFoot);
        for(int tick=0;tick<2;++tick){
            const float start=tick==0?-.393f:.196f,end=tick==0?-.196f:.472f;
            guides.quad(at+V{start,1.945f,-.075f},at+V{start,1.945f,.075f},
                        at+V{end,1.945f,.075f},at+V{end,1.945f,-.075f},prism,lensMat);
        }
    }
    return guides;
}
inline Mesh makeShip(){
    Mesh m;
    auto cells=[&](float edge,float lower,float upper){
        for(float z=lower;z<upper;z+=1.37f){
            const float next=std::min(z+1.35f,upper);
            const V seam=z>19?rgb(62,72,104):z> -5?rgb(47,72,92):rgb(58,78,102);
            m.quad({-edge,0,z},{-edge,0,next},{edge,0,next},{edge,0,z},seam,10);
            m.quad({-.045f,.015f,z},{-.045f,.015f,next},{.045f,.015f,next},{.045f,.015f,z},rgb(116,205,196),2);
            for(float side:{-1.f,1.f}){
                const float a=side*(edge-.32f),b=side*(edge-.22f);
                m.quad({a,.025f,z},{a,.025f,next},{b,.025f,next},{b,.025f,z},rgb(114,203,194),2);
                const float c=side*(edge-.59f),d=side*(edge-.44f);
                m.quad({c,.016f,z+.14f},{c,.016f,z+.28f},{d,.016f,z+.28f},{d,.016f,z+.14f},rgb(238,172,108),2);
            }
        }
        const V cap=rgb(137,195,190),steel=rgb(69,101,121),mount=rgb(40,57,76);
        for(float side:{-1.f,1.f}){
            const float x=side*(edge-.12f);
            shipDeckRail(m,{x,.77f,lower+.08f},{x,.77f,upper-.08f},cap);
            shipDeckRail(m,{x,.27f,lower+.08f},{x,.27f,upper-.08f},steel);
            const int segments=static_cast<int>(std::ceil((upper-lower)/2.3f));
            for(int i=0;i<=segments;i++){
                const float z=mix(lower+.12f,upper-.12f,float(i)/float(segments));
                const V p{x,.77f,z};
                const V a{-.055f,0,-.055f},b{-.055f,0,.055f},c{.055f,0,.055f},d{.055f,0,-.055f};
                shipDeckSlab(m,p+a,p+b,p+c,p+d,.77f,steel,mount);
                const V footing{x,.09f,z};
                shipDeckSlab(m,footing+a*2.f,footing+b*2.f,footing+c*2.f,footing+d*2.f,.09f,steel,mount);
            }
        }
    };
    cells(8.5f,-29,-10);cells(2.8f,-10,-5);cells(11,-5,14);cells(3,14,20);cells(9.6f,20,40);
    // A worn watch dial at Lin's actual lower-deck station. No raised
    // pedestal or directional arrow. Leave the centre under her boots bare.
    const auto& watchStation=flightStops()[0];
    const auto watchMark=[&](float turn,float radius){
        return V{watchStation.x+radius*std::cos(turn),.009f,watchStation.z+radius*std::sin(turn)};
    };
    for(int watchTick=0;watchTick<36;++watchTick){
        const float phase0=2.f*PI*float(watchTick)/36.f,phase1=phase0+2.f*PI/36.f;
        if(watchTick%9==8)continue;
        const float inside=watchTick%9==0?.553f:.669f;
        const V patina=mix(rgb(115,135,142),rgb(189,155,104),rand01(8321u+unsigned(watchTick)));
        m.quad(watchMark(phase0,inside),watchMark(phase1,inside),
               watchMark(phase1,.708f),watchMark(phase0,.708f),patina);
    }
    for(float watchOffset:{-.276f,.103f}){
        const float watchLeft=watchStation.x+watchOffset;
        const float watchRight=watchLeft+(watchOffset<0.f?.221f:.346f);
        const float watchZ=watchStation.z-.916f;
        m.quad({watchLeft,.011f,watchZ},{watchLeft,.011f,watchZ+.087f},
               {watchRight,.011f,watchZ+.087f},{watchRight,.011f,watchZ},rgb(201,154,88),2.f);
    }
    const auto& access=ShipServicePassage;
    const V grate=rgb(66,95,101),metal=rgb(110,151,151),warning=rgb(242,176,92);
    const float x=(access.west+access.east)*.5f;
    for(int i=0;i<15;i++){
        const float start=mix(-10.f,-5.f,float(i)/15.f),end=mix(-10.f,-5.f,float(i+1)/15.f);
        m.quad({access.west,0,start},{access.west,0,end},{access.east,0,end},{access.east,0,start},grate,10);
        m.quad({access.west+.17f,.02f,start+.035f},{access.west+.17f,.02f,start+.07f},
            {access.east-.17f,.02f,start+.07f},{access.east-.17f,.02f,start+.035f},metal);
        if(i%4==1)m.tri({x-.17f,.033f,start+.08f},{x,.033f,start+.25f},{x+.17f,.033f,start+.08f},warning,2);
    }
    for(float edge:{access.west+.07f,access.east-.07f}){
        shipDeckRail(m,{edge,.75f,-9.93f},{edge,.75f,-5.07f},metal);
        for(float z:{-9.94f,-8.34f,-6.76f,-5.11f}){
            shipDeckSlab(m,{edge-.045f,.77f,z-.04f},{edge-.045f,.77f,z+.04f},
                {edge+.045f,.77f,z+.04f},{edge+.045f,.77f,z-.04f},.77f,warning,grate);
        }
    }
    appendShipPressureHull(m);
    return m;
}
#include "ShipGangwayArt.h"
inline void archiveLiftPost(Mesh& mesh,V cap,float radius,float height,V paint,V shade){
    shipDeckSlab(mesh,cap+V{-radius,0,-radius},cap+V{-radius,0,radius},
        cap+V{radius,0,radius},cap+V{radius,0,-radius},height,paint,shade);
}
inline Mesh makeArchiveLiftShaft(){
    Mesh mesh;
    const V lower=archiveLiftWorldPosition(0.f),upper=archiveLiftWorldPosition(1.f);
    const V frame=rgb(96,122,145),shade=rgb(37,54,78),rim=rgb(176,141,102);
    const V cyan=rgb(129,224,221);
    for(float side:{-1.f,1.f}){
        const float x=lower.x+side*2.3f;
        for(float z:{lower.z-2.08f,lower.z+2.08f}){
            const V cap{x,upper.y+2.55f,z};
            archiveLiftPost(mesh,cap,.19f,upper.y-lower.y+3.15f,frame,shade);
            mesh.quad({x-.094f,lower.y+.4f,z-.196f},{x+.094f,lower.y+.4f,z-.196f},
                {x+.094f,upper.y+1.62f,z-.196f},{x-.094f,upper.y+1.62f,z-.196f},cyan,2);
        }
        for(float y=lower.y+3.f;y<upper.y;y+=5.6f){
            shipDeckRail(mesh,{x,y,lower.z-2.08f},{x,y,lower.z+2.08f},frame);
            shipDeckRail(mesh,{x,y+.21f,lower.z-2.08f},{x,y+.21f,lower.z+2.08f},shade);
            archiveLiftPost(mesh,{x,y+.40f,lower.z+2.08f},.24f,.65f,rim,shade);
        }
    }
    for(V station:{lower,upper}){
        const float a=station.z-2.15f,b=station.z+2.15f;
        for(float side:{-1.f,1.f}){
            const float x=station.x+side*2.25f;
            shipDeckSlab(mesh,{x-.39f,station.y+.015f,a},{x-.39f,station.y+.015f,b},
                {x+.39f,station.y+.015f,b},{x+.39f,station.y+.015f,a},.25f,rim,shade);
        }
        const V head=station+V{0,3.45f,2.31f};
        shipDeckSlab(mesh,head+V{-2.7f,0,-.23f},head+V{-2.7f,0,.23f},
            head+V{2.7f,0,.23f},head+V{2.7f,0,-.23f},.32f,frame,shade);
        for(float side:{-1.f,1.f}){
            const V lamp=head+V{side*1.91f,-.31f,-.24f};
            mesh.quad(lamp+V{-.23f,-.19f,0},lamp+V{.23f,-.19f,0},
                lamp+V{.23f,.16f,0},lamp+V{-.23f,.16f,0},station.y==lower.y?rgb(251,185,103):cyan,2);
        }
    }
    // Service structures stay fixed to the landscape and give the car a sense of height.
    for(int i=0;i<3;i++){
        const float lateral[]={-13.2f,10.4f,17.6f};
        const float x=lower.x+lateral[i],z=lower.z+8.2f+float(i)*1.75f;
        const float foot=floorAt(3,x-DawnWorldOrigin.x,z-DawnWorldOrigin.z);
        const float top=lower.y+24.9f+float(i==1?10:0)-float(i==2?7:0);
        const V distant=rgb(83,101,127),dark=rgb(47,61,89);
        archiveLiftPost(mesh,{x,top,z},.79f,top-foot+.52f,distant,dark);
        for(float y=foot+7.7f;y<top-1.8f;y+=5.1f){
            const V landing{x,y,z};
            shipDeckSlab(mesh,landing+V{-1.52f,0,-1.09f},landing+V{-1.52f,0,1.09f},
                landing+V{1.52f,0,1.09f},landing+V{1.52f,0,-1.09f},.29f,distant,dark);
            shipDeckRail(mesh,landing+V{-1.31f,.74f,-1.06f},landing+V{1.31f,.74f,-1.06f},rim);
            const V marker=landing+V{-.52f,-.12f,-1.1f};
            mesh.quad(marker+V{-.23f,-.11f,0},marker+V{.23f,-.11f,0},
                marker+V{.23f,.10f,0},marker+V{-.23f,.10f,0},cyan,2);
        }
        const V crown{x,top+.7f,z};
        shipDeckSlab(mesh,crown+V{-1.10f,0,-1.0f},crown+V{-1.10f,0,1.0f},
            crown+V{1.10f,0,1.0f},crown+V{1.10f,0,-1.0f},.74f,frame,shade);
        archiveLiftPost(mesh,crown+V{0,1.16f,0},.10f,1.18f,rim,shade);
    }
    return mesh;
}
inline Mesh makeArchiveLiftPlatform(){
    Mesh mesh;
    const V metal=rgb(98,123,138),edge=rgb(34,51,69),amber=rgb(235,157,78);
    shipDeckSlab(mesh,{-1.79f,0,-1.57f},{-1.79f,0,1.57f},
        {1.79f,0,1.57f},{1.79f,0,-1.57f},.30f,metal,edge);
    for(float x:{-1.68f,1.68f}){
        shipDeckRail(mesh,{x,.91f,-1.43f},{x,.91f,1.43f},amber);
        shipDeckRail(mesh,{x,.43f,-1.43f},{x,.43f,1.43f},metal);
        for(float z:{-1.43f,0.f,1.43f})archiveLiftPost(mesh,{x,.91f,z},.055f,.9f,amber,edge);
    }
    for(int i=-4;i<=4;i++){
        const float x=float(i)*.34f;
        mesh.quad({x,.013f,-1.53f},{x+.16f,.013f,-1.31f},
            {x+.28f,.013f,-1.31f},{x+.12f,.013f,-1.53f},amber,2);
    }
    return mesh;
}
inline void land(Mesh& m){
    const auto& surfaceGrid=shoreSurfaceGrid();
    const auto& east=surfaceGrid.east;
    const auto& north=surfaceGrid.north;
    const size_t columns=east.size(),rows=north.size();
    std::vector<Vertex> grid(columns*rows);
    for(size_t z=0;z<rows;z++)for(size_t x=0;x<columns;x++){
        const float q=east[x],r=north[z],y=surfaceGrid.heights[z*columns+x];
        float span=(q>7.f&&q<37.f&&r>-.1f&&r<47.f)?.49f:.75f;
        if(q> -11.6f&&q< -2.f&&r> -36.2f&&r< -20.4f){
            // Follow the ramp curvature in the slope tint and lighting.
            // Fade the normal stencil back to the surrounding shore.
            const float margin=std::min({q+11.6f,-2.f-q,r+36.2f,-20.4f-r});
            span=mix(span,.34f,smooth(margin/2.f));
        }
        const V n=unit(V{terrain(q-span,r)-terrain(q+span,r),span*2.f,terrain(q,r-span)-terrain(q,r+span)});
        const float path=shoreTrail(q,r);
        const float clearing=1-smooth((postOfficeGround(q,r)-4.5f)/2.7f);
        grid[z*columns+x]={{q,y,r},n,greenGround(q,r,y,n),15,0,path,clearing};
    }
    const auto shallows=[&](const Vertex& a,const Vertex& b,const Vertex& c){
        const float low=std::min({a.pos.y,b.pos.y,c.pos.y}),high=std::max({a.pos.y,b.pos.y,c.pos.y});
        if(low>WATER+.02f||high<WATER-1.68f)return;
        const auto surfacePoint=[](const Vertex& bed){
            return Vertex{{bed.pos.x,WATER+.012f,bed.pos.z},{0,1,0},{.25f,.54f,.49f},16,0,WATER-bed.pos.y,0};
        };
        m.vertices.insert(m.vertices.end(),{surfacePoint(a),surfacePoint(b),surfacePoint(c)});
    };
    for(size_t z=0;z+1<rows;z++)for(size_t x=0;x+1<columns;x++){
        const size_t a=z*columns+x,b=a+1,d=a+columns,e=d+1;
        m.vertices.insert(m.vertices.end(),{grid[a],grid[d],grid[e],grid[a],grid[e],grid[b]});
        shallows(grid[a],grid[d],grid[e]);
        shallows(grid[a],grid[e],grid[b]);
    }
    constexpr float seaExtent=1024.f;
    m.quad({-seaExtent,WATER,-seaExtent},{-seaExtent,WATER,seaExtent},
        {seaExtent,WATER,seaExtent},{seaExtent,WATER,-seaExtent},rgb(57,135,137),1);
    const auto floor=[](float x,float z){return V{x,surface(x,z)+.14f,z};};
    for(int row=0;row<7;row++)for(int col=0;col<25;col++){
        const float x=-27.f+col*.96f,z=60.65f+row*1.03f;
        const float edge=std::hypot((x+15.0f)*.31f,z-64.2f);
        const auto seed=uint32_t(row*37+col+141);
        if(edge>4.4f||edge>3.65f&&rand01(seed)<.37f)continue;
        const V paint=mix(rgb(102,105,129),rgb(164,149,156),rand01(seed+5));
        m.quad(floor(x+.03f,z+.04f),floor(x+.04f,z+.98f),
            floor(x+.92f,z+.98f),floor(x+.92f,z+.03f),paint,13);
    }
    for(int i=3;i<5;i++){
        const auto& dock=harborStops()[i];
        for(int stepIndex=-3;stepIndex<8;stepIndex++){
            const float z=dock.z+.53f*stepIndex;
            const float x=dock.x+(i==4?.20f*stepIndex:0.f);
            if(terrain(x,z)<WATER+.32f)continue;
            const V planks=mix(rgb(123,105,88),rgb(180,149,110),rand01(77u+i*29u+uint32_t(stepIndex+3)));
            m.quad(floor(x-1.2f,z),floor(x-1.2f,z+.49f),floor(x+1.2f,z+.49f),floor(x+1.2f,z),planks,13);
        }
    }
    constexpr float riftPath[][2]={{76.7f,32.3f},{79.6f,35.9f},{83.9f,39.5f},{85.2f,41.6f},
        {89.2f,44.7f},{92.6f,45.9f},{95.4f,49.9f},{96.1f,54.5f},{97.5f,56.1f}};
    for(int leg=0;leg<8;leg++){
        const V a{riftPath[leg][0],0,riftPath[leg][1]},b{riftPath[leg+1][0],0,riftPath[leg+1][1]};
        const V tangent=unit(b-a),offset{tangent.z*.73f,0,-tangent.x*.73f};
        const int pieces=std::max(1,int(horizontal(a,b)/.96f));
        auto lifted=[&](V p){return floor(p.x,p.z);};
        for(int i=0;i<pieces;i++){
            const V from=mix(a,b,float(i)/pieces),to=mix(a,b,(i+.84f)/pieces);
            const V color=mix(rgb(119,132,135),rgb(166,160,131),rand01(296u+leg*53u+i*37u));
            m.quad(lifted(from-offset),lifted(to-offset),lifted(to+offset),lifted(from+offset),color,13);
        }
    }
}
inline void shoreTuft(Mesh& m,V p,float height,float width,uint32_t seed,V shade){
    // Radial blades share a rooted base but have independent bends. Wind
    // weight follows the distance along each blade, down to zero at the soil.
    const float yaw=rand01(seed)*2.f*PI;
    for(uint32_t i=0;i<9;++i){
        const uint32_t key=seed+103u*i;
        const float angle=yaw+2.39996f*i;
        const V outward{std::cos(angle),0,std::sin(angle)},side{-outward.z,0,outward.x};
        const float spread=rand01(key+12u);
        const float rise=height*(.57f+.47f*rand01(key+7u))*(1.f-.32f*spread);
        const float radius=width*(.061f+.079f*rand01(key+8u));
        const V base=p+outward*(width*.56f*spread);
        const V arc=outward*(width*(.25f+spread*.93f))+V{rise*.15f,0,rise*.06f};
        const V elbow=base+V{0,rise*.61f,0}+arc*.28f;
        const V tip=base+V{0,rise,0}+arc;
        const V n=unit(outward+V{0,1.7f,0});
        const V leaf=shade*(.86f+.23f*rand01(key+16u));
        const V gold=mix(leaf,rgb(235,219,139),.17f+.21f*rand01(key+18u));
        const Vertex a{base-side*radius,n,leaf*.51f,24.f,0.f};
        const Vertex b{base+side*radius,n,leaf*.55f,24.f,0.f};
        const Vertex c{elbow+side*(radius*.64f),n,leaf,24.f,rise*.31f};
        const Vertex e{elbow-side*(radius*.64f),n,leaf,24.f,rise*.31f};
        const Vertex peak{tip,n,gold,24.f,rise*.94f};
        m.vertices.insert(m.vertices.end(),{a,b,c,a,c,e,e,c,peak});
    }
}
// Salt bleached, paired wheel stones. Seat each corner on the same triangle
// as the visible ground and bury the sides under the irregular verge.
inline void layRadioPaths(Mesh& bank){
    const auto& radioGrid=shoreSurfaceGrid();
    const auto radioFoot=[&](V pt,float lift){
        return V{pt.x,radioGrid.height(pt.x,pt.z)+lift,pt.z};
    };
    // Old tidal working pads. They are part of the landscape and stay under
    // both the real radio mesh and the cinematic cutout, including when the
    // desk is not yet interactable. Split every marking on the visible land
    // triangles rather than leaving rigid, hovering paving over the slope.
    for(int site:{0,3}){
        const auto housing=shoreRadioHousing(shoreRadioStops()[site]);
        const V across{housing.forward.z,0,-housing.forward.x},along=housing.forward;
        const V origin=housing.at;
        const bool desk=site==3;
        struct PadPoint{V at;float u,v;};
        const auto point=[&](float x,float z){
            const V delta=V{x,0,z}-origin;
            return PadPoint{{x,radioGrid.height(x,z),z},dot(delta,across),dot(delta,along)};
        };
        const auto paint=[&](const PadPoint& a,const PadPoint& b,const PadPoint& c,
                             float l,float r,float front,float back,float cut,V tint,float lift){
            if(std::max(a.u,std::max(b.u,c.u))<l||std::min(a.u,std::min(b.u,c.u))>r||
               std::max(a.v,std::max(b.v,c.v))<front||std::min(a.v,std::min(b.v,c.v))>back)return;
            std::array<PadPoint,14> poly={a,b,c},next{};
            const std::array<std::array<float,3>,8> limits={{{1,0,r},{-1,0,-l},{0,1,back},{0,-1,-front},
                {1,1,r+back-cut},{1,-1,r-front-cut},{-1,1,back-l-cut},{-1,-1,-l-front-cut}}};
            int n=3;
            for(const auto& plane:limits){
                int count=0;
                const auto distance=[&](const PadPoint& p){return plane[2]-p.u*plane[0]-p.v*plane[1];};
                for(int i=0;i<n;++i){
                    const auto& p=poly[i];const auto& q=poly[(i+1)%n];
                    const float da=distance(p),db=distance(q);
                    const bool ina=da>=0.f,inb=db>=0.f;
                    if(ina)next[count++]=p;
                    if(ina!=inb&&da!=0.f&&db!=0.f){
                        const float t=da/(da-db);
                        next[count++]={mix(p.at,q.at,t),mix(p.u,q.u,t),mix(p.v,q.v,t)};
                    }
                }
                if(count<3)return;
                n=count;poly=next;
            }
            const V up{0,lift,0};
            for(int i=2;i<n;++i)bank.tri(poly[0].at+up,poly[i-1].at+up,poly[i].at+up,tint);
        };
        const auto& xs=radioGrid.east;const auto& zs=radioGrid.north;
        const auto baseAt=[](const auto& axis,float value){
            const auto found=std::upper_bound(axis.begin(),axis.end(),value);
            return found==axis.begin()?size_t(0):size_t(found-axis.begin()-1);
        };
        const V mortar=desk?rgb(91,103,104):rgb(98,114,106);
        const V wash=desk?rgb(93,116,115):rgb(99,128,123);
        const V chalk=rgb(181,179,146),silt=rgb(129,139,122);
        for(size_t j=baseAt(zs,origin.z-2.59f);j+1<zs.size()&&zs[j]<origin.z+2.59f;++j){
            for(size_t i=baseAt(xs,origin.x-2.59f);i+1<xs.size()&&xs[i]<origin.x+2.59f;++i){
                const auto a=point(xs[i],zs[j]),b=point(xs[i+1],zs[j]);
                const auto d=point(xs[i],zs[j+1]),e=point(xs[i+1],zs[j+1]);
                const auto cast=[&](const PadPoint& a,const PadPoint& b,const PadPoint& c){
                    const float half=desk?1.23f:1.67f;
                    const float back=desk?.97f:1.18f,front=desk?-1.06f:-1.25f;
                    paint(a,b,c,-half-.15f,half+.16f,front-.08f,back+.105f,.36f,mortar,.012f);
                    for(int row=0;row<(desk?4:5);++row){
                        const float h=(back-front)/float(desk?4:5);
                        const float start124=front+row*h+.018f,end124=start124+h-.029f;
                        const float shift=(row%3-1)*.121f;
                        for(int cell=0;cell<3;++cell){
                            const float l=cell==0?-half:cell==1?-.43f+shift:.41f-shift;
                            const float r=cell==0?-.454f+shift:cell==1?.386f-shift:half;
                            const auto k=static_cast<uint32_t>(8329+row*107+cell*19+site);
                            const V color=mix(silt,chalk,.23f+.69f*rand01(k));
                            paint(a,b,c,l,r,start124,end124,.051f,color,.021f);
                        }
                    }
                    // Salt left by the old high tide, leaking out from under
                    // the seaward edge, not another strip across the path.
                    for(int k=0;k<3;++k){
                        const float v=-1.02f+float(k)*.64f;
                        const float start=k==1?half+.028f:half-.039f;
                        const float out=half+.25f+(k==1?.14f:.062f);
                        paint(a,b,c,start,out,v,v+.48f,.074f,wash,.014f);
                        paint(a,b,c,start+.115f,out+.016f,v+.14f,v+.315f,.037f,
                            mix(wash,chalk,.44f+.09f*k),.016f);
                    }
                };
                cast(a,d,e);cast(a,e,b);
            }
        }
    }
    const auto radioRut=[&](const auto& route,unsigned pathSeed,V mineral){
        for(size_t leg=1;leg<route.size();++leg){
            const V from=route[leg-1],to=route[leg];
            const float run=horizontal(from,to);
            if(run<.55f)continue;
            const V along=unit(to-from),across{-along.z,0,along.x};
            const int intervals=std::max(1,int(run/.72f));
            for(int row=0;row<intervals;++row){
                const unsigned rowKey=pathSeed+unsigned(leg)*409u+unsigned(row)*17u;
                const V mid=mix(from,to,(float(row)+.5f)/float(intervals));
                if(horizontal(mid,route.front())<1.16f||horizontal(mid,route.back())<.86f)continue;
                for(float side:{-1.f,1.f}){
                    const unsigned key=rowKey+(side>0.f?8u:0u);
                    if(rand01(key)<.14f)continue;
                    const V centre=mid+across*(side*(.41f+.095f*rand01(key+1u)))+
                                   along*(.14f*(rand01(key+2u)-.5f));
                    const V reach=along*(.16f+.096f*rand01(key+3u));
                    const V width=across*(.081f+.058f*rand01(key+4u));
                    const V chalk=mix(rgb(150,127,98),mineral,.26f+.63f*rand01(key+5u));
                    shipDeckSlab(bank,radioFoot(centre-reach-width,.022f),
                        radioFoot(centre-reach+width*.72f,.019f),
                        radioFoot(centre+reach*.82f+width,.023f),
                        radioFoot(centre+reach-width*.85f,.021f),.092f,chalk,chalk*.67f);
                }
            }
        }
    };
    radioRut(RadioWestPath,7401u,rgb(213,173,112));
    radioRut(RadioEastPath,9803u,rgb(217,207,172));
    radioRut(RadioDockPath,12371u,rgb(181,180,143));

    // The arrows are solids aligned with the outbound legs. Paint both
    // faces in the same world direction, including when seen on the return.
    const auto radioMarker=[&](const auto& route,V verge,bool bells){
        if(route.size()<2||shoreRadioPathDistance(verge.x,verge.z)<1.60f)return;
        const V root=radioFoot(verge,0.f),axis=unit(route[1]-route[0]);
        const V face{-axis.z,0,axis.x};
        const auto mark=[&](float along,float up,float out){
            return root+axis*along+V{0,up,0}+face*out;
        };
        const V timber=rgb(105,82,60),iron=rgb(54,70,69),rim=rgb(195,161,99);
        const V paint=bells?rgb(41,94,95):rgb(66,77,113);
        const V inlay=bells?rgb(246,186,98):rgb(247,233,187);
        const auto post=[&](float radius,float bottom,float top,V finish,V sides){
            shipDeckSlab(bank,mark(-radius,top,-radius),mark(-radius,top,radius),
                         mark(radius,top,radius),mark(radius,top,-radius),top-bottom,finish,sides);
        };
        post(.146f,-.42f,.22f,rim,iron);
        post(.085f,.17f,2.81f,rim,timber);
        post(.102f,1.81f,1.93f,rim,iron);
        post(.105f,2.72f,2.83f,rim,iron);
        // Pointed nose, bevelled tail, bronze edge strip.
        constexpr float mx[]{-.91f,.50f,1.02f,.50f,-.91f,-.98f,-.98f};
        constexpr float my[]{1.98f,1.98f,2.33f,2.68f,2.68f,2.61f,2.05f};
        for(int i=0;i<7;++i){
            const int j=(i+1)%7;
            bank.quad(mark(mx[i],my[i],-.103f),mark(mx[j],my[j],-.103f),
                      mark(mx[j],my[j],.103f),mark(mx[i],my[i],.103f),i<2?iron:rim);
        }
        for(float side:{-1.f,1.f}){
            const float depth=side*.103f;
            for(int i=0;i<7;++i){
                const int j=(i+1)%7;
                const int a=side>0.f?i:j,b=side>0.f?j:i;
                bank.tri(mark(0,2.33f,depth),mark(mx[a],my[a],depth),mark(mx[b],my[b],depth),paint);
            }
            const auto stripe=[&](float x,float y,float w,float w2,float h,V pigment){
                const float z=side*.112f;
                bank.quad(mark(x-w*side,y,z),mark(x+w*side,y,z),
                          mark(x+w2*side,y+h,z),mark(x-w2*side,y+h,z),pigment);
            };
            stripe(-.16f,2.598f,.686f,.686f,.032f,rim);
            stripe(-.16f,2.032f,.686f,.686f,.032f,rim);
            if(bells){
                for(float bell:{-.564f,-.068f}){
                    stripe(bell,2.213f,.169f,.087f,.285f,inlay);
                    stripe(bell,2.174f,.20f,.20f,.046f,inlay);
                    stripe(bell,2.095f,.044f,.044f,.075f,rim);
                }
            }else{
                for(int tube=0;tube<3;++tube){
                    const float foot=2.12f+.081f*tube;
                    stripe(-.62f+.28f*tube,foot,.082f,.082f,2.509f-foot,inlay);
                }
                stripe(-.34f,2.515f,.426f,.426f,.035f,rim);
            }
            bank.tri(mark(.346f,2.33f-side*.199f,side*.112f),mark(.778f,2.33f,side*.112f),
                     mark(.346f,2.33f+side*.199f,side*.112f),inlay);
        }
    };
    radioMarker(RadioWestPath,{-10.30f,0,-26.35f},true);
    radioMarker(RadioEastPath,{-3.06f,0,-24.91f},false);
}
inline void flora(Mesh& m){
    // Low, intermittent salt grass outside the ruts. Skip every crossing
    // using distance to the complete network, including the dock branch.
    const auto radioGrass=[&](const auto& route,unsigned seed){
        for(size_t leg=1;leg<route.size();++leg){
            const V a=route[leg-1],b=route[leg];
            if(horizontal(a,b)<1.f)continue;
            const V side=unit(V{a.z-b.z,0,b.x-a.x});
            for(unsigned i=0;i<4;++i){
                const unsigned key=seed+unsigned(leg)*83u+i*11u;
                const V at=mix(a,b,(float(i)+rand01(key))*.25f)+
                           side*((i%2?1.f:-1.f)*(1.32f+.53f*rand01(key+1u)));
                if(shoreRadioPathDistance(at.x,at.z)<1.30f||shoreTrail(at.x,at.z)>.51f||
                   horizontal(at,route.front())<2.45f||horizontal(at,route.back())<2.45f)continue;
                const float soil=shoreSurfaceGrid().height(at.x,at.z);
                if(soil>WATER+.24f)shoreTuft(m,{at.x,soil-.047f,at.z},.29f+.18f*rand01(key+2u),
                    .17f,key+3u,mix(rgb(119,149,102),rgb(190,177,109),rand01(key+4u)));
            }
        }
    };
    radioGrass(RadioWestPath,6411u);
    radioGrass(RadioEastPath,8313u);
    radioGrass(RadioDockPath,11703u);
    for(uint32_t i=0;i<5600;i++){
        const uint32_t n=i*71+17;
        const bool foreground=i<2600;
        float x=foreground?mix(-35,37,rand01(n)):mix(-113,114,rand01(n));
        float z=foreground?mix(-50,25,rand01(n+1)):mix(-49,138,rand01(n+1));
        float y=terrain(x,z);
        if(y<WATER+.23f||postOfficeGround(x,z)<5.6f||shoreTrail(x,z)>.53f||
            std::hypot((x+15.5f)*.60f,z-63.5f)<5.8f)continue;
        float patch=noise(x*.65f,z*.65f);
        if(!foreground&&patch<-.24f)continue;
        const float coastal=smooth((x-12.f)*.028f);
        V shade=mix(mix(rgb(100,146,86),rgb(71,132,115),coastal),
            mix(rgb(181,195,106),rgb(148,183,145),coastal),sat(rand01(n+3)*.72f+patch*.5f));
        const float tall=mix(.34f,.71f,rand01(n+2))*mix(.81f,1.28f,rand01(n+11));
        const float spread=mix(.145f,.34f,rand01(n+4));
        shoreTuft(m,{x,shoreSurfaceGrid().height(x,z)-.042f,z},tall,spread,n+6u,shade);
        if(patch>-.16f){
            for(unsigned j=0;j<3;++j){
                const float angle=rand01(n+51u+j)*2.f*PI;
                const float offset=.31f+.51f*rand01(n+61u+j);
                const float sx=x+offset*std::cos(angle),sz=z+offset*std::sin(angle);
                const float sy=terrain(sx,sz);
                if(sy<WATER+.22f||shoreTrail(sx,sz)>.39f||postOfficeGround(sx,sz)<5.6f)continue;
                shoreTuft(m,{sx,shoreSurfaceGrid().height(sx,sz)-.042f,sz},tall*(.46f+.36f*rand01(n+81u+j)),
                    spread*.83f,n+3451u+j*337u,shade*.94f);
            }
        }
        if(rand01(n+4)>.967f){
            V p{x,y-.02f,z},top=p+V{.07f,tall+.23f,-.04f};
            m.quad(p-V{.012f,0,0},p+V{.012f,0,0},top+V{.008f,0,0},top-V{.008f,0,0},rgb(118,132,76));
            V bloom=rand01(n+6)>.4f?rgb(249,198,107):rgb(231,225,175);
            for(int j=0;j<5;j++){
                float a=j*PI*.4f;
                V t=top+V{std::cos(a)*.15f,.03f,std::sin(a)*.15f};
                m.tri(top,t+V{.07f,0,.04f},t-V{.07f,0,.04f},bloom);
            }
        }
    }
}
