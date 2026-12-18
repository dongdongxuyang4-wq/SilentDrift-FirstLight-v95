#pragma once

// Archive's existing north sea gallery, first pair of open lights.
// Include after Art.h. This is depth-writing static dressing only.
namespace ArchiveReceiptReveal {
inline void append(Mesh& mesh){
    const ArchiveGallery121::Masonry masonry{mesh};
    constexpr float bayZ=95.15f;
    // Same loaded opening as appendSeaGallery118: depth zero,
    // n zero, the open central light. Keep the entire central seawalk clear.
    constexpr float glassLo=5.751f,glassHi=6.535f;
    constexpr float fore=.566f,rear=1.173f;
    const V limestone=rgb(125,123,116),ear=rgb(86,91,96);
    const V keel=rgb(61,71,83),salt=rgb(147,144,129),agedBronze=rgb(116,98,77);
    for(float side:{-1.f,1.f}){
        const auto box=[&](float l,float r,float lo,float hi,float z0,float z1,V tint){
            masonry.box(side*l,side*r,lo,hi,bayZ+z0,bayZ+z1,tint);
        };
        const auto point=[&](float u,float y,float z){return V{side*u,y,bayZ+z};};
        const auto reveal=[&](V a,V b,V c,V d,V tint){
            if(side>0.f)mesh.quad(a,b,c,d,tint);
            else mesh.quad(b,a,d,c,tint);
        };

        // The front ankles overlap the actual y14.294..14.430 sill.
        // They run into the physical mullion and the existing lintel,
        // not across the opening or into the central sea frame.
        box(glassLo-.023f,glassLo+.054f,14.416f,16.988f,fore,.812f,ear);
        box(glassHi-.056f,glassHi+.054f,14.416f,16.988f,fore,.812f,ear);
        box(glassLo+.008f,glassHi-.008f,14.412f,14.459f,.590f,.962f,limestone);
        box(glassLo+.034f,glassHi-.038f,16.935f,16.988f,.592f,.925f,keel);

        // Two small inward-facing reveals, subtly splayed into the deep end.
        // Their muted tone distinguishes jamb, sill and true sea behind it.
        reveal(point(glassLo+.054f,14.446f,.73f),point(glassLo+.054f,16.938f,.73f),
               point(glassLo+.015f,16.910f,rear),point(glassLo+.015f,14.455f,rear),limestone);
        reveal(point(glassHi-.056f,14.446f,.73f),point(glassHi+.004f,14.455f,rear),
               point(glassHi+.004f,16.910f,rear),point(glassHi-.056f,16.938f,.73f),ear);
        reveal(point(glassLo+.054f,14.449f,.77f),point(glassLo+.015f,14.449f,rear),
               point(glassHi+.004f,14.449f,rear),point(glassHi-.056f,14.449f,.77f),limestone);
        reveal(point(glassLo+.054f,16.945f,.73f),point(glassHi-.056f,16.945f,.73f),
               point(glassHi+.004f,16.911f,rear),point(glassLo+.015f,16.911f,rear),keel);

        // A few finishes only where weather would reach the existing stone.
        // No emissive material, second cabinet, large gold curves or glass quad.
        box(glassLo+.082f,glassLo+.192f,14.456f,14.472f,.666f,.864f,salt);
        box(glassHi-.153f,glassHi-.093f,14.454f,14.466f,.786f,.930f,salt);
        box(glassHi-.074f,glassHi-.045f,16.59f,16.78f,.613f,.689f,agedBronze);
    }
}
}
