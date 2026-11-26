# OpenGL GLTF Bezier

Renderizado en tiempo real en **OpenGL 3.3 Core** (C++) de dos modelos esqueléticos animados en formato **GLTF** (**Fantasy Warrior** y **Hell Wolf**), alineados sobre el mismo plano base (`Y = 0`), con el lobo recorriendo una trayectoria sobre una curva de Bézier detrás del guerrero.

## Características principales
- **Renderizado esquelético (`SkinnedModel`)**: carga de mallas, animaciones por huesos (`bone matrices`), texturas y control de inversión de coordenadas UV (`flipUV`).
- **Alineación espacial**: ambos personajes comparten el plano de suelo `Y = 0` con orientación corregida y escalado/posición coherentes en escena.
- **Trayectoria de Bézier**: movimiento suave del Hell Wolf a lo largo de una curva de Bézier ubicado detrás del Fantasy Warrior.
- **Interfaz y cámara**: integración con **GLFW**, **GLAD** y **Dear ImGui** para inspección y control en tiempo real.

## Stack y dependencias
- **Lenguaje y entorno**: C++ en Windows (`x64`) con Visual Studio (`.slnx` / `.vcxproj`).
- **Gráficos y matemáticas**: OpenGL 3.3 Core, **GLM**.
- **Carga de modelos e imágenes**: **Assimp** (GLTF) y **STB_Image** (`stb_image.h`).
- **Ventana e UI**: **GLFW**, **GLAD** y **Dear ImGui**.

## Estructura del proyecto
- `OpenGL_GLTF_Bezier2.cpp`: punto de entrada, configuración de OpenGL 3.3, cámara, evaluación de curva de Bézier, renderizado de modelos animados e interfaz ImGui.
- `OpenGL_GLTF_Bezier2.slnx` / `.vcxproj` / `.vcxproj.filters`: configuración de solución y proyecto de Visual Studio.
- `imgui.ini`: estado guardado de ventanas de Dear ImGui.
- `.gitignore`: exclusión de carpetas de compilación y caché (`x64/`, `.vs/`, etc.).
