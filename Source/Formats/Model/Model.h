#pragma once

// Model previews: small readers for the common 3D formats, which gather a file's triangles into one mesh placed as the file places its
// parts, and a software rasterizer that draws the mesh. All of it runs in the preview job.

typedef struct Prog__Json Prog__Json;
typedef struct Prog__Xml Prog__Xml;

// A run of a model's triangles drawn alike: `count` indices from `first`, in `color`, straight RGBA, times the model's picture `image`
// unless that is UINT32_MAX. A reader gives only `first`, each run ending where the next starts, and a color of 0 for the default.
typedef struct Prog_MeshPart {
    u64 first, count;
    u32 color, image;  // the color's alpha is how much it hides what is behind it, with `blend`
    u32 bare;          // while read, the color for when its picture does not decode, 0 for `color`
    b32 blend;         // see-through by the color's, the vertices' and the picture's alphas, rather than solid with the picture's cut out
} Prog_MeshPart;

// A 3D model's mesh as the GPU draws it: positions, Y up, each vertex's texture coordinate, from a picture's top left, and straight RGBA
// color, three indices a triangle, all in range, in parts, with its pictures and its bounds' center and radius.
typedef struct Prog_ModelShape {
    f32 *positions;
    f32 *uvs;
    u32 *colors;
    u32 vertexCount;
    u32 *indices;
    u64 indexCount;
    Prog_MeshPart *parts;
    u32 partCount;
    P_Image *images;
    u32 imageCount;
    f32 center[3];
    f32 radius;
    b32 zUp;  // the file's Z was up, which the positions turned to Y
} Prog_ModelShape;

// ponytail: a file is read whole, so larger ones get no preview; reading the formats in pieces lifts it if that ever matters.
#define Prog_ModelMaxBytes Megabytes(256)

// Pictures a model's materials use that are read at most, and the side of the square they are shrunk to fit for the inspector and for
// thumbnails.
#define Prog_ModelMaxImages 16
#define Prog_ModelImageSide 1024
#define Prog_ModelThumbnailImageSide 256

typedef struct Prog_ArrayF32 { ArrayHeader header; f32 *v; } Prog_ArrayF32;
typedef struct Prog_ArrayMeshPart { ArrayHeader header; Prog_MeshPart *v; } Prog_ArrayMeshPart;
typedef struct Prog_ArrayImage { ArrayHeader header; P_Image *v; } Prog_ArrayImage;
typedef struct Prog_ArrayString { ArrayHeader header; String *v; } Prog_ArrayString;

// A picture a reader found, decoded on a lane of its own while the reader goes on, into an arena of its own.
typedef struct Prog__Picture {
    String name, bytes;
    Arena arena;
    P_Image image;
} Prog__Picture;

typedef struct Prog__Pictures {
    P_Mutex mutex;
    P_Condition wake;
    Prog__Picture list[Prog_ModelMaxImages];
    u32 count, next;
    b32 closed;  // the reader is done, so no more come
} Prog__Pictures;

typedef struct Prog_Mesh {
    Prog_ArrayF32 positions;  // x, y and z of each vertex
    Prog_ArrayU32 indices;    // the three vertices of each triangle; one out of range, as a broken file can give, leaves its triangle out
    // Once a vertex has them, each vertex's texture coordinate, from a picture's top left, and straight RGBA color; the vertices before
    // are padded to 0 and Prog_ModelUnset, and so are those after when the shape is made.
    Prog_ArrayF32 uvs;
    Prog_ArrayU32 colors;
    Prog_ArrayMeshPart parts;  // none draws every triangle in the default color
    Prog_ArrayImage images;    // the parts' pictures, with the name each was read by
    Prog_ArrayString imageNames;
    String path;               // the file, next to which the pictures it names are looked for
    i32 imageSide;             // the pictures are read to fit this square; 0 reads none
    Prog__Pictures *pictures;  // where they are queued to decode alongside the reading, or NULL to decode them as they come
    b32 zUp;                   // Z points up rather than Y
} Prog_Mesh;

// A vertex color left unset: the default gray in a part without a color or picture of its own, else white.
#define Prog_ModelUnset 0x00FFFFFFu

// A row-major 3 by 4 matrix: x' = m[0] x + m[1] y + m[2] z + m[3], and so on.
typedef struct Prog__Affine { f32 m[12]; } Prog__Affine;

// A corner of a face by its point and the other values it was given, which together make one vertex of the mesh.
typedef struct Prog__MeshCorner { u32 point, a, b, c; } Prog__MeshCorner;

// The vertices made so far, found again by their corner: each point's chain of the corners made from it, as a point has only a few that
// differ, which is much faster than hashing every corner.
typedef struct Prog__Corners {
    u32 *first;             // each point's last made, UINT32_MAX for none
    u32 *next, *vertex;     // each made one's next in its point's chain and its vertex
    Prog__MeshCorner *keys;
    u64 count, capacity;
} Prog__Corners;

struct Prog__Json {
    String key;          // its name, in an object
    String text;         // a string's characters with escapes as written, or a number's or keyword's
    String raw;          // the whole value as written, as the MCP server hands a call's params on
    Prog__Json **items;  // an object's or array's members
    u64 count;
    u8 kind;             // '{', '[', '"', or 'v' for a number, true, false or null
};

// The most nodes a model's tree is gone through, far more than real scenes have.
#define Prog__ModelVisits (1u << 20)

typedef struct Prog__BlendBlock { u64 old; const u8 *data; u64 length; u32 sdna; u32 count; u32 code; } Prog__BlendBlock;
typedef struct Prog__ArrayBlendBlock { ArrayHeader header; Prog__BlendBlock *v; } Prog__ArrayBlendBlock;
typedef struct Prog__BlendIndex { MapHeader header; struct { u64 key; u32 value; } *v; } Prog__BlendIndex;

typedef struct Prog__Blend {
    u32 pointer;           // 4 or 8 bytes
    Prog__ArrayBlendBlock blocks;  // in the file's order
    Prog__BlendIndex byOld;        // each block's index by the address it had when it was written, which pointers in other blocks name
    // The SDNA: field names, type names and sizes, and each struct's type and fields as (type, name) pairs.
    String *names, *types;
    u16 *typeSizes;
    u16 **structs;
    u32 nameCount, typeCount, structCount;
} Prog__Blend;

#define Prog__BlendCode(a, b, c, d) ((u32)(a) | (u32)(b) << 8 | (u32)(c) << 16 | (u32)(d) << 24)

// A mesh as polygons, which its modifiers change: its points, its faces, each the corners from faceStart up to the next face's, the point,
// texture coordinate and color of each corner, when it has them, and each face's material slot.
typedef struct Prog__BlendPolys {
    f32 *points;
    u64 pointCount;
    u32 *faceStart, *faceLook;
    u64 faceCount;
    u32 *cornerPoint, *cornerColor;
    f32 *cornerUv;
    u64 cornerCount;
} Prog__BlendPolys;

typedef struct Prog__Usd {
    String file;
    b32 counts64;          // arrays start with a 64-bit count, from version 0.7
    String *tokens;
    u32 tokenCount;
    const u8 *strings;    // each string value's token, four bytes each
    u32 stringCount;
    u32 *fieldTokens;
    u64 *fieldValues;
    u32 fieldCount;
    i32 *fieldSets;
    u32 fieldSetCount;
    u32 *pathParent, *pathToken;  // each path's parent, UINT32_MAX for the root, and its last element
    b8 *pathProperty;             // the element is a property, ".points", rather than a prim
    u32 pathCount;
    u32 *specPath, *specFieldSet, *specType;
    u32 specCount;
    u32 xformOpOrder;     // the token, or UINT32_MAX
} Prog__Usd;

struct Prog__Xml {
    String name, attributes, text;
    Prog__Xml *first, *last, *next;
};

// Elements by their ids, kept as pointers.
typedef struct Prog__XmlIds { MapHeader header; struct { String key; u64 value; } *v; } Prog__XmlIds;

typedef enum Prog_ModelKind {
    Prog_ModelKind_None,
    Prog_ModelKind_Obj,
    Prog_ModelKind_Stl,
    Prog_ModelKind_Ply,
    Prog_ModelKind_Gltf,
    Prog_ModelKind_Glb,
    Prog_ModelKind_Fbx,
    Prog_ModelKind_Blend,
    Prog_ModelKind_Usd,
    Prog_ModelKind_Usdc,
    Prog_ModelKind_Usdz,
    Prog_ModelKind_Usda,
    Prog_ModelKind_Dae,
    Prog_ModelKind_3mf,
    Prog_ModelKind_3ds,
    Prog_ModelKind_Count,
} Prog_ModelKind;

// Mesh.c
function u32 *Prog__MeshColors(Arena *arena, Prog_Mesh *mesh);
function f32 *Prog__MeshUvs(Arena *arena, Prog_Mesh *mesh);
function void Prog__MeshPart(Arena *arena, Prog_Mesh *mesh, u32 color, u32 image, u32 bare);
function void Prog__MeshLook(Arena *arena, Prog_Mesh *mesh, const Prog_MeshPart *look);
function void Prog__MeshAlpha(Prog_MeshPart *look, f32 alpha);
function u32 Prog__LinearColor(f32 r, f32 g, f32 b, f32 a);
function b32 Prog__DecodeImage(Arena *arena, String model, i32 side, String name, String bytes, P_Image *out);
function u32 Prog__MeshImage(Arena *arena, Prog_Mesh *mesh, String name, String bytes);
function Prog__Affine Prog__AffineMultiply(Prog__Affine a, Prog__Affine b);
function Prog__Affine Prog__AffineCompose(const f32 t[3], const f32 q[4], const f32 s[3]);
function void Prog__EulerQuaternion(const f32 degrees[3], f32 q[4]);
function void Prog__MeshPoint(f32 *out, const Prog__Affine *place, f32 x, f32 y, f32 z);
function void Prog__MeshTriangle(Arena *arena, Prog_Mesh *mesh, u32 a, u32 b, u32 c);
function b32 Prog__IsSpace(char c);
function b32 Prog__Number(const char **at, const char *end, f64 *value);

// Obj.c
function Prog__Corners Prog__CornersMake(Arena *arena, u64 points, u64 corners);
function u32 Prog__CornersFind(const Prog__Corners *corners, Prog__MeshCorner key);
function void Prog__CornersAdd(Prog__Corners *corners, Prog__MeshCorner key, u32 vertex);
function String Prog__Word(const char **at, const char *end);
function String Prog__LineRest(const char **at, const char *end);
function b32 Prog__ReadObj(Arena *arena, String data, const P_CancelToken *cancel, Prog_Mesh *mesh);

// Stl.c
function b32 Prog__ReadStl(Arena *arena, String data, const P_CancelToken *cancel, Prog_Mesh *mesh);

// Ply.c
function b32 Prog__ReadPly(Arena *arena, String data, const P_CancelToken *cancel, Prog_Mesh *mesh);

// Gltf.c
function Prog__Json *Prog__JsonValue(Arena *arena, const char **at, const char *end, u32 depth);
function Prog__Json *Prog__JsonGet(const Prog__Json *object, String key);
function u64 Prog__JsonCount(const Prog__Json *node, u64 fallback);
function i32 Prog__Hex(char c);
function String Prog__UriName(Arena *arena, String text);
function b32 Prog__ReadGltf(Arena *arena, String path, String data, b32 binary, const P_CancelToken *cancel, Prog_Mesh *mesh);

// Fbx.c
function b32 Prog__ReadFbx(Arena *arena, String data, const P_CancelToken *cancel, Prog_Mesh *mesh);

// Blend.c
function u32 Prog__Read32(const u8 *at);
function u64 Prog__Read64(const u8 *at);
function const Prog__BlendBlock *Prog__BlendAt(const Prog__Blend *blend, const Prog__BlendBlock *owner, u64 old);
function u32 Prog__BlendStruct(const Prog__Blend *blend, String name);
function u64 Prog__BlendPointer(const Prog__Blend *blend, u32 type, const u8 *base, u64 limit, String name);
function i64 Prog__BlendInt(const Prog__Blend *blend, u32 type, const u8 *base, u64 limit, String name);
function b32 Prog__BlendFloats(const Prog__Blend *blend, u32 type, const u8 *base, u64 limit, String name, f32 *out, u32 count);
function String Prog__BlendName(const u8 *at, u64 limit);
function b32 Prog__BlendReadPolys(Arena *arena, const Prog__Blend *blend, const Prog__BlendBlock *block, u32 lookCount, Prog__BlendPolys *out);
function Prog__Affine Prog__BlendPlace(const Prog__Blend *blend, u32 objectType, const Prog__BlendBlock *object, u32 depth);
function b32 Prog__ReadBlend(Arena *arena, String data, const P_CancelToken *cancel, Prog_Mesh *mesh);

// BlendModifiers.c
function void Prog__BlendModify(Arena *arena, const Prog__Blend *blend, const Prog__BlendBlock *object, u32 lookCount, Prog__BlendPolys *polys);

// Usd.c
function b32 Prog__ReadUsd(Arena *arena, String path, String data, const P_CancelToken *cancel, Prog_Mesh *mesh);

// UsdText.c
function b32 Prog__UsdIsText(String data);
function b32 Prog__UsdParseText(Arena *arena, String data, Prog__Usd *usd);

// Collada.c
function Prog__Xml *Prog__XmlParse(Arena *arena, String data, const P_CancelToken *cancel);
function b32 Prog__XmlIs(const Prog__Xml *element, String name);
function Prog__Xml *Prog__XmlChild(const Prog__Xml *element, String name);
function String Prog__XmlValue(const Prog__Xml *element, String name);
function f64 Prog__XmlNumber(const Prog__Xml *element, String name, f64 fallback);
function f32 *Prog__XmlNumbers(Arena *arena, String text, u64 limit, u64 *count);
function Prog__Xml *Prog__XmlAt(const Prog__XmlIds *ids, String reference);
function b32 Prog__ReadCollada(Arena *arena, String data, const P_CancelToken *cancel, Prog_Mesh *mesh);

// 3mf.c
function b32 Prog__Read3mf(Arena *arena, String data, const P_CancelToken *cancel, Prog_Mesh *mesh);

// 3ds.c
function b32 Prog__Read3ds(Arena *arena, String data, const P_CancelToken *cancel, Prog_Mesh *mesh);

// Model.c

// Whether `path` names a 3D model the readers know, by its extension.
function b32 Prog_IsModel(String path);
function Prog_ModelKind Prog_ModelKindOf(String path);
function b32 Prog_ReadModel(Arena *arena, Prog_ModelKind kind, String path, String data, const P_CancelToken *cancel, Prog_Mesh *mesh);

// Draw.c

// A picture of Prog_PreviewSize squared of the 3D model in the file of `size` bytes at `path`; NULL for a file that is not one or does not read.
// The model at `path` as a mesh for the GPU, Y up, with only triangles whose vertices are there, and the center and radius of its bounds.
function b32 Prog_ModelMesh(Arena *arena, String path, u64 size, const P_CancelToken *cancel, Prog_ModelShape *shape);
function void Prog_SortByKey(Arena *arena, const f32 *keys, u32 *order, u64 count);
function u32 *Prog_DrawMesh(Arena *arena, const Prog_ModelShape *shape, i32 size, const P_CancelToken *cancel);
function b32 Prog__ModelShape(Arena *arena, const Prog_Mesh *mesh, Prog_ModelShape *shape);
