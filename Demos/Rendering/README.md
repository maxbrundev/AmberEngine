# Rendering demo

The Sponza atrium of the Khronos glTF sample assets at night, drawn with the `StandardPBR` shader of Amber Engine and lit by point lights: fire in the four hanging braziers, candles, cold lights in the galleries and moonlight falling through the open roof. A row of spheres in the nave shows the PBR material from polished to rough, in metal and in plastic.

<p align="center">
  <img src="../../.github/screenshots/rendering-demo-nave.jpg" alt="The nave of Sponza at night: braziers, fireflies, a moon ray and the row of PBR spheres">
</p>

| | |
|---|---|
| <img src="../../.github/screenshots/rendering-demo-brazier.jpg" alt="A hanging brazier with flames, sparks and glowing coals"> | <img src="../../.github/screenshots/rendering-demo-materials.jpg" alt="Two rows of spheres, gold and red, from polished to rough"> |
| <img src="../../.github/screenshots/rendering-demo-moon.jpg" alt="Moon rays falling through the open roof under a starry sky"> | <img src="../../.github/screenshots/rendering-demo-water.jpg" alt="Water in a stone basin reflecting a cold light"> |
| <img src="../../.github/screenshots/rendering-demo-gallery.jpg" alt="A gallery lit by candles, with curtains between the columns"> | |

## Controls

| Input | Action |
|---|---|
| W A S D | Move |
| Q E | Down and up |
| Left Shift | Move faster |
| Right mouse button (hold) | Look around |

## Shaders

Amber Engine has no particle system. The particles of the demo are one plane drawn many times by its material (the GPU Instances setting), and the vertex shader places every instance from its number and the time. The shaders of the demo are in `Assets/Shaders`. Each shader is explained [step by step](https://www.maxbrundev.com/amber-engine/shaders/), with live pictures:

| Shader | Use |
|---|---|
| [`Particles.glsl`](https://www.maxbrundev.com/amber-engine/shaders/particles.html) | Particles that are born on a disc and rise. The flames, the sparks, the smoke and the candle flames are four materials of this shader. |
| [`Fireflies.glsl`](https://www.maxbrundev.com/amber-engine/shaders/fireflies.html) | Particles that wander in a box, the fireflies of the nave. |
| [`Embers.glsl`](https://www.maxbrundev.com/amber-engine/shaders/embers.html) | Glowing coals made with cellular noise. |
| [`Water.glsl`](https://www.maxbrundev.com/amber-engine/shaders/water.html) | The water of the basins: waves made of four sines, the reflection of the lights and a Fresnel term. |
| [`Sky.glsl`](https://www.maxbrundev.com/amber-engine/shaders/sky.html) | The night sky: stars and a moon, drawn on a large sphere. |
| [`LightShaft.glsl`](https://www.maxbrundev.com/amber-engine/shaders/lightshaft.html) | The moon rays, cylinders drawn with additive blending. |
| [`Cloth.glsl`](https://www.maxbrundev.com/amber-engine/shaders/cloth.html) | The `StandardPBR` shader of the engine with wind in the vertex shader, for the curtains and the drapes. |

The number of fireflies (600) and of particles is the GPU Instances setting of each material: raise it to load the renderer.

## Credits

Sponza model by Frank Meinl, Crytek, after the original model by Marko Dabrovic, with the PBR textures of Alexandre Pestana, converted to glTF for the [Khronos glTF Sample Assets](https://github.com/KhronosGroup/glTF-Sample-Assets/tree/main/Models/Sponza). Khronos distributes it under the CRYENGINE Limited License Agreement, see `Assets/Sponza/LICENSE.md`.

The materials in `Assets/Materials/Sponza` were written for Amber Engine from the glTF file of the model.
