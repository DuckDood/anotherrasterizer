# Software rasterizer
## CPU Rasterizer written in C with SDL3
![Suzanne, the blender monkey](screenshot.png)

## Features
    * True 3D rendering
    * OBJ parser
    * Normals and UVs
    * Perspective correction
    * near plane clipping


## Try it out
You can find a web build [here](https://duckdood.github.io/terra/rasterizer/)

## Building locally (tested in GNU/Linux with GCC)
You will need SDL3 headers.
```
git clone https://github.com/DuckDood/anotherrasterizer.git
cd anotherrasterizer
make
```
This will put a binary in the build/ directory.

## Credits
Mostly [this video by Sebastian Lague](https://www.youtube.com/watch?v=yyJ-hdISgnw), though I adapted mine to work a bit more like OpenGL (W component division).
[This StackOverflow post](https://stackoverflow.com/questions/24441631/how-exactly-does-opengl-do-perspectively-correct-linear-interpolation) for stuff relating to perspective correction,
[This StackOverflow post](https://stackoverflow.com/questions/74911430/how-can-i-near-clip-vertices-in-homogenous-clip-space-w-xyz-w) for near plane clipping,
and [this StackOverflow post](https://stackoverflow.com/questions/9120032/determine-winding-of-a-2d-triangles-after-triangulation) for math related to backface culling.


## AI use
The only AI use would be AI overview on Google Search, I don't think I ever purposefully conversed with it nor have I given it any of my code to read.

## Technical info
This rasterizer operates by taking in a bunch of vertex data comprised of positions, UVs, and normals, and then transforms them using transformation matrices in order to change coordinate systems. It then performs near plane clipping, which slices triangles that intersect with the near plane so they can be rendered without strange negative divisions. It then divides each of the vertices components with the W component (not the Z component!) to perform perspective division, and then rasterizes with perspective correction also using the W component.
