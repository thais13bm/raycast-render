# Raycast and 3D scenes modeling

A C++17 CPU raycasting project with an interactive Dear ImGui interface and OpenGL display.

The implementation calculates ray intersections, shadows, textures, and Phong lighting from scratch. OpenGL is used to display the generated framebuffer and the interface.

## Features

- CPU raycasting
- Perspective and parallel cameras
- Point, directional, and spot lights
- Shadows
- Phong lighting
- Textures on planes
- Sphere, cylinder, cone, plane, cube, and triangle mesh primitives
- Object selection and copying
- Object removal
- Translation, scale, rotation, shear, mirroring, and arbitrary-axis rotation
- Material and ambient-light editing
- Intersection and lighting calculators
- Scene loading and saving
- Reusable custom object groups

## Preview

<img src="./example_outputs/raycast_render_print.png" alt="Example output" width="700">

## Building

### Requirements

- C++17
- CMake 3.16 or newer
- GLFW
- OpenGL
- Dear ImGui
- `stb_image.h`

Dear ImGui is included in `external/`. CMake downloads `stb_image.h` during configuration.

With GLFW installed through vcpkg on Windows:

```powershell
cmake -S . -B build -A x64 `
  -DCMAKE_TOOLCHAIN_FILE="C:/path/to/vcpkg/scripts/buildsystems/vcpkg.cmake"
cmake --build build --config Debug
```

Run the default scene:

```powershell
.\build\Debug\raytracer.exe
```

Run a specific scene:

```powershell
.\build\Debug\raytracer.exe scenes\scene1.txt
```

## Interface

- **ADICIONAR:** add a sphere, cylinder, cone, or cube.
- **REMOVER:** remove the selected object.
- **COPIAR:** copy the selected object with a translation.
- **SALVAR:** save the scene to a text file.
- **CONFIG > CAMERA:** edit the camera and projection.
- **CONFIG > LIGHT:** edit ambient light.
- **RAYCAST:** inspect a custom ray intersection.
- Left-click an object to select it.
- ESC to deselect the object.
- Drag with the right mouse button to orbit the camera.
- Use **TRANSFORMACAO** to edit the selected object's position and shape.

<img src="./example_outputs/print_menu.png" alt="Example output" width="700">


## Scene file format

Scene files are plain text files located in `scenes/`. Lines beginning with `#` are comments.

### Camera and scene

```text
camera
EYE_X EYE_Y EYE_Z
LOOKAT_X LOOKAT_Y LOOKAT_Z
UP_X UP_Y UP_Z
FOCAL_LENGTH

janela
WINDOW_WIDTH WINDOW_HEIGHT WINDOW_DEPTH

cameraWindow
CENTER_X CENTER_Y 0
WINDOW_WIDTH WINDOW_HEIGHT

ambient
AMBIENT_R AMBIENT_G AMBIENT_B

background
BACKGROUND_R BACKGROUND_G BACKGROUND_B
```

`WINDOW_DEPTH` is retained in the scene format, but it does not affect the current render. The active renderer uses `FOCAL_LENGTH` for perspective and the `cameraWindow` width and height to generate rays. `WINDOW_DEPTH` is only referenced by the legacy `renderFixedCamera` method, which is not used by the current render path.

### Lights

```text
light point
POSITION_X POSITION_Y POSITION_Z
INTENSITY_R INTENSITY_G INTENSITY_B

light directional
DIRECTION_X DIRECTION_Y DIRECTION_Z
INTENSITY_R INTENSITY_G INTENSITY_B

light spot
POSITION_X POSITION_Y POSITION_Z
DIRECTION_X DIRECTION_Y DIRECTION_Z
THETA_DEGREES
INTENSITY_R INTENSITY_G INTENSITY_B
```

The legacy `light PX PY PZ / IR IG IB` syntax is also accepted as a point light.

### Sphere

```text
sphere
CENTER_X CENTER_Y CENTER_Z
RADIUS
KA_R KA_G KA_B
KD_R KD_G KD_B
KS_R KS_G KS_B
SHININESS
T TX TY TZ
S SX SY SZ
R RX RY RZ
```

Optional transformations:

- `T`: translation
- `S`: scale
- `R`: rotation in degrees

Shear (`H`) is supported only by triangle meshes. Spheres, cylinders, cones, and planes do not support shear. Sphere scaling must be uniform and positive; rotation has no geometric effect on a sphere.

### Cylinder

```text
cylinder
BASE_X BASE_Y BASE_Z
AXIS_X AXIS_Y AXIS_Z
RADIUS HEIGHT
KA_R KA_G KA_B
KD_R KD_G KD_B
KS_R KS_G KS_B
SHININESS
HAS_CAPS
T TX TY TZ
S SX SY SZ
R RX RY RZ
```

`HAS_CAPS` accepts `1`, `true`, `0`, or `false`. It defaults to `true`.

### Cone

```text
cone
BASE_X BASE_Y BASE_Z
AXIS_X AXIS_Y AXIS_Z
RADIUS HEIGHT
KA_R KA_G KA_B
KD_R KD_G KD_B
KS_R KS_G KS_B
SHININESS
HAS_BASE
T TX TY TZ
S SX SY SZ
R RX RY RZ
```

`HAS_BASE` accepts `1`, `true`, `0`, or `false`. It defaults to `true`.

For cylinders and cones, `R` changes the axis orientation without moving the base. `S` uses the primitive's local dimensions: X and Z scale the radius equally, while Y scales the height. Scale factors must be positive.

### Cube

```text
cube
KA_R KA_G KA_B
KD_R KD_G KD_B
KS_R KS_G KS_B
SHININESS
T TX TY TZ
S SX SY SZ
R RX RY RZ
H HX HY HZ
```

A cube is represented as a unit triangle mesh.

### Plane

```text
plane
POINT_X POINT_Y POINT_Z
NORMAL_X NORMAL_Y NORMAL_Z
KA_R KA_G KA_B
KD_R KD_G KD_B
KS_R KS_G KS_B
SHININESS
texture TEXTURE_PATH PATCH_SIZE
textureRegion AXIS LIMIT [below]
T TX TY TZ
S SX SY SZ
R RX RY RZ
```

`texture` and `textureRegion` are optional.

- `TEXTURE_PATH`: relative to the scene file or project root.
- `PATCH_SIZE`: optional texture repetition size.
- `AXIS`: `x`, `y`, or `z`.
- `LIMIT`: numeric region boundary.
- `below`: optionally applies the texture below the boundary.

Example:

```text
plane
0 0 0
0 1 0
0.65 0.65 0.65
0.12 0.65 0.72
0.15 0.15 0.15
32
texture assets/areia.jpg 100
textureRegion x -500
```

### Triangle mesh

```text
mesh
v X Y Z
v X Y Z
v X Y Z
f V1 V2 V3
f V1 V2 V3
endmesh
KA_R KA_G KA_B
KD_R KD_G KD_B
KS_R KS_G KS_B
SHININESS
T TX TY TZ
S SX SY SZ
R RX RY RZ
H HX HY HZ
```

Faces contain three vertex indices. Positive indices start at `1`; negative indices are allowed and refer from the end of the vertex list.

### Custom groups

```text
custom
GROUP_NAME
# Objects belonging to the group
sphere
0 0 0
1
0.1 0.1 0.1
0.8 0.8 0.8
1.0 1.0 1.0
32
endcustom

# Instance
GROUP_NAME
T 10 0 5
S 2 2 2
R 0 45 0
H 0 0 0
```

## Saving scenes

Use **SAVE** or the save prompt displayed when closing the program. The `.txt` extension is added automatically if omitted.

## Example scenes

- `scene1.txt`: spheres, cylinder, cone, and planes
- `AP1.txt`: primitives and a triangle mesh
- `tarefa_06.txt`: reusable custom groups
- `projeto_final_salva.txt`: default scene

If the perspective looks off, adjust the camera’s focal length (or the window limits).

## Project structure

```text
assets/       Textures
external/     Third-party dependencies, including Dear ImGui
header/       Class headers
scenes/       Scene files
src/          Source code
build/        CMake build directory
```
