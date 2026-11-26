\# 🦴🦖 Esqueleto y Dinosaurio GLTF en OpenGL con Curvas de Bézier



> Escena 3D en \*\*C++ / OpenGL 3.3\*\* que carga dos modelos GLTF animados con huesos (un esqueleto y un dinosaurio) sobre un suelo gris. El dinosaurio \*\*sobrevuela al esqueleto\*\* recorriendo un \*\*óvalo cerrado construido con curvas de Bézier cúbicas\*\*.



\---



\## 👩‍💻 Autora



| Campo      | Dato                                |

|------------|-------------------------------------|

| \*\*Nombre\*\* | Karol Daniela Sánchez Pineda        |

| \*\*Código\*\* | 6014352                            |



\---



\## 📸 Captura del programa



!\[Captura del programa](docs/captura.png)



> \*El esqueleto animado en el centro, el suelo gris y la curva de Bézier amarilla por la que vuela el dinosaurio.\*



\---



\## 📑 Tabla de contenido



1\. \[Descripción general](#-descripción-general)

2\. \[Características](#-características)

3\. \[Tecnologías y librerías](#-tecnologías-y-librerías)

4\. \[Estructura del proyecto](#-estructura-del-proyecto)

5\. \[Arquitectura del software](#-arquitectura-del-software)

6\. \[Explicación de cada componente](#-explicación-de-cada-componente)

7\. \[Fundamento matemático](#-fundamento-matemático)

8\. \[Controles](#-controles)

9\. \[Panel de control (ImGui)](#-panel-de-control-imgui)

10\. \[Compilación y ejecución](#-compilación-y-ejecución)

11\. \[Solución de problemas](#-solución-de-problemas)

12\. \[Posibles mejoras](#-posibles-mejoras)



\---



\## 📖 Descripción general



El programa muestra una escena con tres elementos:



1\. \*\*Suelo gris\*\*: un modelo GLTF (caja de 40 × 40) incrustado en el código.

2\. \*\*Esqueleto\*\*: modelo GLTF con huesos y animación, al centro de la escena.

3\. \*\*Dinosaurio\*\*: modelo GLTF con huesos y animación, que \*\*vuela por encima de la cabeza del esqueleto\*\* siguiendo un óvalo de curvas de Bézier. Gira para mirar siempre hacia donde avanza.



Toda la escena se ilumina con el modelo de \*\*Phong\*\* (ambiente + difusa + especular), y todos los parámetros se pueden modificar en tiempo real desde un panel \*\*Dear ImGui\*\*.



\---



\## ✨ Características



\- ✅ Carga de modelos \*\*GLTF/GLB\*\* con \*\*Assimp\*\*.

\- ✅ \*\*Animación esquelética (skinning)\*\* calculada en CPU y aplicada en el vertex shader (hasta 128 huesos, 4 huesos por vértice).

\- ✅ \*\*Normalización automática\*\* de cada modelo: se escala a una altura objetivo, se centra en XZ y se apoya en `y = 0`.

\- ✅ \*\*Óvalo cerrado de Bézier\*\*: 4 curvas cúbicas unidas con continuidad suave.

\- ✅ \*\*Velocidad constante\*\* del dinosaurio gracias a una tabla de longitud de arco.

\- ✅ \*\*Orientación automática\*\* del dinosaurio usando la tangente de la curva.

\- ✅ Parámetros de vuelo: altura, inclinación (pitch), alabeo (roll), vaivén y giro del modelo.

\- ✅ \*\*Iluminación Phong\*\* ajustable en vivo.

\- ✅ \*\*Cámara orbital\*\* con mouse y desplazamiento por teclado.

\- ✅ \*\*Rutas con respaldo\*\*: busca primero la carpeta del computador y, si no existe, usa `Assets/` relativa al proyecto.

\- ✅ Soporte de texturas externas y \*\*embebidas\*\* (`\*0`, `\*1`, ...).



\---



\## 🛠 Tecnologías y librerías



| Librería            | Para qué se usa                                                    |

|---------------------|--------------------------------------------------------------------|

| \*\*OpenGL 3.3 Core\*\* | API gráfica de renderizado                                         |

| \*\*GLFW\*\*            | Ventana, contexto OpenGL, teclado y mouse                          |

| \*\*GLAD\*\*            | Carga de funciones de OpenGL                                       |

| \*\*GLM\*\*             | Matemática: vectores, matrices, cuaterniones                       |

| \*\*Assimp\*\*          | Importar modelos GLTF/GLB (mallas, huesos, animaciones, materiales)|

| \*\*stb\_image\*\*       | Cargar texturas (PNG, JPG, etc.)                                   |

| \*\*Dear ImGui\*\*      | Interfaz gráfica de control                                        |

| \*\*C++17\*\*           | `std::filesystem` para el manejo de rutas                          |



\---



\## 📁 Estructura del proyecto



```text

OpenGL\_GLTF\_Bezier2/

│

├── main.cpp                      # Todo el programa (un solo archivo)

├── README.md                     # Este documento

│

├── docs/

│   └── captura.png               # Captura de pantalla del programa

│

└── Assets/                       # Respaldo si no existen las rutas absolutas

&#x20;   └── Models/

&#x20;       ├── Skeleton/

&#x20;       │   └── scene.gltf        # Esqueleto animado

&#x20;       ├── Dino/

&#x20;       │   └── scene.gltf        # Dinosaurio animado

&#x20;       └── Floor/

&#x20;           └── scene.gltf        # (Opcional) suelo propio

```



\### Orden de búsqueda de los modelos



```text

Esqueleto  ─►  C:\\Users\\olsos\\OneDrive\\esqueleto   ─(si no existe)─►  Assets\\Models\\Skeleton

Dinosaurio ─►  C:\\Users\\olsos\\OneDrive\\dino        ─(si no existe)─►  Assets\\Models\\Dino

Suelo      ─►  Assets\\Models\\Floor\\scene.gltf      ─(si no existe)─►  suelo gris incrustado (se escribe en la carpeta temporal)

```



\---



\## 🏗 Arquitectura del software



\### Vista general por capas



```text

┌──────────────────────────────────────────────────────────────────┐

│                        CAPA DE APLICACIÓN                        │

│                              main()                              │

│   Inicialización · Bucle principal · Entrada · Escena · Limpieza │

└──────────────┬───────────────────────┬───────────────────────────┘

&#x20;              │                       │

┌──────────────▼──────────┐ ┌──────────▼────────────────────────────┐

│    CAPA DE INTERFAZ     │ │         CAPA DE LÓGICA DE ESCENA      │

│       Dear ImGui        │ │  ObjectState · Cámara orbital         │

│  Sliders y checkboxes   │ │  BezierOval (trayectoria del dino)    │

└─────────────────────────┘ └──────────┬────────────────────────────┘

&#x20;                                      │

┌──────────────────────────────────────▼───────────────────────────┐

│                    CAPA DE RECURSOS / RENDER                     │

│   SkinnedModel (carga, animación, dibujo)   ShaderProgram        │

│   Vertex · MeshPart                          Shaders GLSL        │

└──────────────────────────────────────┬───────────────────────────┘

&#x20;                                      │

┌──────────────────────────────────────▼───────────────────────────┐

│                      CAPA DE LIBRERÍAS                           │

│     GLFW · GLAD · GLM · Assimp · stb\_image · OpenGL 3.3 Core     │

└──────────────────────────────────────────────────────────────────┘

```



\### Diagrama de clases



```text

┌───────────────────────────┐        ┌────────────────────────────┐

│       ShaderProgram       │        │        BezierOval          │

├───────────────────────────┤        ├────────────────────────────┤

│ + id : unsigned int       │        │ + totalLength : float      │

├───────────────────────────┤        │ - ctrl\_ : vector<vec3>     │

│ + use()                   │        │ - cum\_  : vector<float>    │

│ + setMat4 / setVec3       │        ├────────────────────────────┤

│ + setInt / setFloat       │        │ + build(rx, rz)            │

│ - compileStage()          │        │ + point(t) : vec3          │

└───────────────────────────┘        │ + tangent(t) : vec3        │

&#x20;                                    │ + tFromDist(s) : float     │

&#x20;                                    │ + sample(n) : vector<vec3> │

&#x20;                                    └────────────────────────────┘



┌─────────────────────────────────────────────────────────────────┐

│                          SkinnedModel                           │

├─────────────────────────────────────────────────────────────────┤

│ + meshes : vector<MeshPart>        + boneMatrices : vector<mat4>│

│ + hasAnimations, loadedOk, useSkinning                          │

│ + autoNormMatrix, autoNormStatic, uprightFix : mat4             │

├─────────────────────────────────────────────────────────────────┤

│ + SkinnedModel(path, targetHeight, flipUV, pitchFixDeg)         │

│ + updateAnimation(timeSec)                                      │

│ + draw(shader, modelMat)                                        │

│ - loadModel() · collectMeshesFromNode() · processMesh()         │

│ - getOrLoadTexture() · computeNorm()                            │

│ - readNodeHierarchy() · interpVec3() · interpQuat()             │

└──────────────────────────────┬──────────────────────────────────┘

&#x20;                              │ contiene 1..N

&#x20;                 ┌────────────▼─────────────┐   ┌──────────────────┐

&#x20;                 │        MeshPart          │   │      Vertex      │

&#x20;                 ├──────────────────────────┤   ├──────────────────┤

&#x20;                 │ vao, vbo, ebo            │──►│ position (vec3)  │

&#x20;                 │ indexCount, diffuseTex   │   │ normal   (vec3)  │

&#x20;                 │ baseColor, nodeLocalMat  │   │ texCoord (vec2)  │

&#x20;                 │ cpuVerts                 │   │ boneIds  (ivec4) │

&#x20;                 └──────────────────────────┘   │ weights  (vec4)  │

&#x20;                                                └──────────────────┘



┌───────────────────────────┐

│       ObjectState         │

├───────────────────────────┤

│ position : vec3           │

│ rotationDeg : vec3        │

│ scale : float             │

└───────────────────────────┘

```



\### Flujo de ejecución



```text

&#x20;                   ┌───────────────┐

&#x20;                   │    INICIO     │

&#x20;                   └───────┬───────┘

&#x20;                           ▼

&#x20;       ┌───────────────────────────────────────┐

&#x20;       │ 1. Inicializar GLFW, ventana y GLAD   │

&#x20;       │ 2. Registrar callbacks (mouse/scroll) │

&#x20;       │ 3. Inicializar Dear ImGui             │

&#x20;       │ 4. Compilar shaders (malla y línea)   │

&#x20;       │ 5. Cargar suelo, esqueleto y dino     │

&#x20;       │ 6. Crear buffer de la línea de Bézier │

&#x20;       └───────────────────┬───────────────────┘

&#x20;                           ▼

&#x20;             ┌───────────────────────────┐

&#x20;        ┌───►│  ¿Ventana cerrada?        │──── sí ──► Limpieza ─► FIN

&#x20;        │    └─────────────┬─────────────┘

&#x20;        │                  │ no

&#x20;        │                  ▼

&#x20;        │    ┌───────────────────────────┐

&#x20;        │    │ Calcular dt · leer teclado│

&#x20;        │    └─────────────┬─────────────┘

&#x20;        │                  ▼

&#x20;        │    ┌───────────────────────────┐

&#x20;        │    │ Construir panel ImGui     │

&#x20;        │    └─────────────┬─────────────┘

&#x20;        │                  ▼

&#x20;        │    ┌───────────────────────────┐

&#x20;        │    │ Calcular cámara (view/proj)│

&#x20;        │    │ Enviar uniforms de luz    │

&#x20;        │    └─────────────┬─────────────┘

&#x20;        │                  ▼

&#x20;        │    ┌───────────────────────────┐

&#x20;        │    │ Dibujar suelo             │

&#x20;        │    │ Animar + dibujar esqueleto│

&#x20;        │    │ Avanzar en la curva       │

&#x20;        │    │ Animar + dibujar dino     │

&#x20;        │    │ Dibujar línea de Bézier   │

&#x20;        │    │ Dibujar interfaz ImGui    │

&#x20;        │    └─────────────┬─────────────┘

&#x20;        │                  ▼

&#x20;        │         Intercambiar buffers

&#x20;        └──────────────────┘

```



\---



\## 🔍 Explicación de cada componente



\### 1. `findAssetsRoot()` y funciones `resolve\*File()`

Localizan los archivos GLTF. `findAssetsRoot()` sube hasta 6 niveles de carpetas desde el directorio actual buscando `Assets/`. `resolveModelFile()` busca `scene.gltf` o `scene.glb` y, si no los encuentra, cualquier `.gltf`/`.glb` dentro de la carpeta.



\### 2. `ShaderProgram`

Encapsula la compilación y el enlace de los shaders, e incluye métodos para enviar uniforms (`setMat4`, `setVec3`, `setInt`, `setFloat`). Se usan dos programas:



| Programa        | Uso                                                |

|-----------------|----------------------------------------------------|

| `meshShader`    | Dibujar modelos con skinning, texturas y Phong     |

| `lineShader`    | Dibujar la curva de Bézier como línea de un color  |



\### 3. `SkinnedModel`

Es el corazón del render. Para cada modelo:



1\. \*\*Carga\*\* con Assimp (`aiProcess\_Triangulate | aiProcess\_LimitBoneWeights`).

2\. \*\*Recorre los nodos\*\* y crea un `MeshPart` por malla (VAO, VBO, EBO, textura, color).

3\. \*\*Extrae huesos y pesos\*\* (máximo 4 por vértice, 128 en total).

4\. \*\*Normaliza\*\* el tamaño: mide la malla ya deformada en el instante 0 y calcula una matriz que la escala a la altura objetivo, la centra en XZ y apoya su base en `y = 0`.

5\. \*\*Anima\*\*: `updateAnimation(t)` recorre la jerarquía de nodos, interpola posición, rotación (con \*slerp\*) y escala, y calcula la matriz final de cada hueso.

6\. \*\*Dibuja\*\*: envía las matrices de huesos al shader y dibuja cada malla.



Si la malla con huesos no tiene medidas válidas, el modelo cambia automáticamente a \*\*pose estática\*\*.



\### 4. `BezierOval`

Construye la trayectoria del dinosaurio. Ver \[Fundamento matemático](#-fundamento-matemático).



| Método          | Función                                                          |

|-----------------|------------------------------------------------------------------|

| `build(rx, rz)` | Genera los 16 puntos de control y la tabla de longitud de arco   |

| `point(t)`      | Posición en la curva para `t ∈ \[0,1)`                            |

| `tangent(t)`    | Dirección de avance (para orientar al dino)                      |

| `tFromDist(s)`  | Convierte distancia recorrida en parámetro `t` (velocidad constante) |

| `sample(n)`     | Devuelve `n` puntos para dibujar la línea                        |



\### 5. `ObjectState` y `buildModelMatrix()`

Guardan posición, rotación (X, Y, Z en grados) y escala del esqueleto, y construyen su matriz de modelo: `T · Ry · Rx · Rz · S`.



\### 6. Cámara orbital

Se controla con tres valores globales (`gYaw`, `gPitch`, `gDist`) y un punto objetivo `gTarget`. La posición de la cámara se calcula en coordenadas esféricas alrededor del objetivo.



\### 7. Shaders GLSL



\*\*Vertex shader (`kMeshVertShader`)\*\*

\- Recibe posición, normal, UV, `boneIds` y `weights`.

\- Si `uUseSkinning == 1`, mezcla hasta 4 matrices de huesos ponderadas por sus pesos.

\- Transforma a espacio mundo, proyecta y pasa los datos al fragment shader.



\*\*Fragment shader (`kMeshFragShader`)\*\*

\- Toma el color de la textura o el color base del material.

\- Calcula la iluminación \*\*Phong\*\* y voltea la normal en caras traseras (no se usa \*culling\*).



\---



\## 📐 Fundamento matemático



\### Curva de Bézier cúbica



Dados 4 puntos de control `P0, P1, P2, P3`:



```text

B(u) = (1-u)³·P0 + 3(1-u)²·u·P1 + 3(1-u)·u²·P2 + u³·P3        u ∈ \[0, 1]



B'(u) = 3(1-u)²·(P1-P0) + 6(1-u)·u·(P2-P1) + 3u²·(P3-P2)       (tangente)

```



\### Óvalo con 4 curvas



Se definen 4 puntos sobre los ejes del óvalo, con `rx` (semieje lateral) y `rz` (semieje adelante-atrás):



```text

&#x20;       D (0, 0, -rz)

&#x20;           ·

&#x20;  C ·      ┼      · A          A = ( rx, 0,   0)

(-rx,0,0)   │    (rx,0,0)       B = (  0, 0,  rz)

&#x20;           ·                   C = (-rx, 0,   0)

&#x20;       B (0, 0, rz)            D = (  0, 0, -rz)

```



Cada cuarto de elipse se aproxima con una Bézier cúbica usando la constante



```text

k = 0.5522847498   (= 4/3 · (√2 - 1))

```



Los puntos de control intermedios se desplazan `k·rx` o `k·rz` desde cada vértice. Como el óvalo se cierra con `D → A`, los 4 segmentos forman una curva \*\*cerrada y suave\*\*. Si `rz > rx`, queda alargado de adelante hacia atrás.



\### Velocidad constante



Recorrer `t` linealmente \*\*no\*\* da velocidad constante. Por eso `build()` muestrea la curva en 400 puntos y acumula la longitud de arco en `cum\_`. Luego `tFromDist(s)` busca (con búsqueda binaria) a qué `t` corresponde la distancia `s` y la interpola.



\### Orientación del dinosaurio



```text

yaw = atan2(tangente.x, tangente.z) + giroDelModelo

```



Si la velocidad es negativa, la tangente se invierte para que el dino mire en el sentido en que avanza.



\### Matriz de modelo del dinosaurio



```text

M = T(posición + altura + vaivén) · Ry(yaw) · Rx(pitch) · Rz(roll) · S(escala)

```



con `vaivén = amplitud · sin(2 · tiempo)`.



\### Skinning



```text

skinMat  = Σ ( boneMatrix\[id\_i] · peso\_i )        i = 0..3

posFinal = uModel · skinMat · posición



boneMatrix = inverso(raíz) · transformaciónGlobal(nodo) · offset(hueso)

```



\### Iluminación de Phong



```text

color = (ambiente + difusa) · albedo + especular



ambiente = Ka · luz

difusa   = Kd · max(N·L, 0) · luz

especular = Ks · max(V·R, 0)^brillo · luz

```



\---



\## 🎮 Controles



\### Mouse



| Acción               | Efecto                    |

|----------------------|---------------------------|

| Clic izquierdo + arrastrar | Orbitar la cámara   |

| Rueda                | Acercar / alejar          |



\### Teclado



| Tecla        | Efecto                                       |

|--------------|----------------------------------------------|

| `W` / `S`    | Mover la cámara adelante / atrás             |

| `A` / `D`    | Mover la cámara izquierda / derecha          |

| `Q` / `E`    | Bajar / subir la cámara                      |

| `←` / `→`    | Rotar el esqueleto en el eje Y               |

| `↑` / `↓`    | Rotar el esqueleto en el eje X               |

| `R`          | Reiniciar el esqueleto y la cámara           |

| `ESC`        | Salir                                        |



> Las teclas se ignoran mientras escribes en el panel de ImGui.



\---



\## 🎛 Panel de control (ImGui)



\### Objeto (esqueleto)

| Control                  | Descripción                                    |

|--------------------------|------------------------------------------------|

| Posición / Rotación / Escala | Transformación del esqueleto               |

| Usar huesos / animación  | Activa o desactiva el skinning                 |

| Animar (reproducir)      | Pausa o reproduce la animación                 |

| Velocidad animación      | Multiplicador de velocidad                     |

| Mostrar suelo            | Muestra u oculta el suelo                      |



\### Dinosaurio (curva de Bézier)

| Control                    | Descripción                                          |

|----------------------------|------------------------------------------------------|

| Radio lateral (X)          | Ancho del óvalo                                      |

| Radio adelante-atrás (Z)   | Largo del óvalo                                      |

| Velocidad dino             | Unidades por segundo (negativo = sentido contrario)  |

| Escala dino                | Tamaño del dinosaurio                                |

| Giro del modelo (grados)   | Corrige hacia dónde "mira" el modelo                 |

| Altura de vuelo            | Altura sobre el suelo                                |

| Inclinación (pitch)        | Cabeza arriba o abajo                                |

| Alabeo (roll)              | Inclinación lateral (alas)                           |

| Vaivén                     | Oscilación suave vertical al volar                   |

| Mover dino / Mostrar curva | Activa el movimiento / muestra la línea amarilla     |

| Usar huesos dino           | Activa o desactiva el skinning del dinosaurio        |



\### Cámara

Distancia, Yaw, Pitch y punto Objetivo.



\### Iluminación Phong

Posición y color de la luz, y coeficientes ambiente, difusa, especular y brillo (\*shininess\*).



\---



\## ⚙️ Compilación y ejecución



\### Requisitos

\- Compilador compatible con \*\*C++17\*\* (MSVC / Visual Studio 2019 o superior recomendado).

\- Las librerías: GLFW, GLAD, GLM, Assimp, stb\_image y Dear ImGui (con sus \*backends\* `imgui\_impl\_glfw` e `imgui\_impl\_opengl3`).

\- GPU con soporte de \*\*OpenGL 3.3\*\* o superior.



\### Pasos

1\. Clona o descarga el proyecto.

2\. Configura las rutas de \*include\* y \*lib\* de las dependencias en tu IDE.

3\. Verifica las rutas de los modelos. Edita estas constantes en `main.cpp` si es necesario:

&#x20;  ```cpp

&#x20;  static const fs::path SKELETON\_ABS\_DIR = R"(C:\\Users\\olsos\\OneDrive\\esqueleto)";

&#x20;  static const fs::path DINO\_ABS\_DIR     = R"(C:\\Users\\olsos\\OneDrive\\dino)";

&#x20;  ```

&#x20;  O coloca los modelos en `Assets/Models/Skeleton/` y `Assets/Models/Dino/`.

4\. Compila y ejecuta.

5\. Revisa la consola: debe aparecer `\[OK] Cargado: ...` para cada modelo.



\---



\## 🩺 Solución de problemas



| Problema                                    | Solución                                                                                 |

|---------------------------------------------|------------------------------------------------------------------------------------------|

| El dino no aparece                          | Revisa que la consola muestre `\[OK] Cargado: ...\\dino\\...`. Si hay error, verifica la ruta |

| El dino camina de lado o de reversa         | Ajusta \*\*Giro del modelo\*\* (prueba 90, 180 o -90)                                        |

| El dino tiene la cabeza hacia el suelo      | Ajusta \*\*Inclinación (pitch)\*\* (prueba 90, -90 o 180)                                    |

| Las alas quedan verticales                  | Ajusta \*\*Alabeo (roll)\*\* (prueba 90 o -90)                                               |

| Un modelo se ve deformado                   | Desmarca \*\*Usar huesos\*\* para ver la pose estática                                       |

| Un modelo se ve sin textura                 | Revisa en consola el aviso `No se pudo cargar la textura del modelo`                     |

| Error de shader                             | Revisa que tu GPU soporte OpenGL 3.3 y mira el mensaje en consola                        |



\---



\## 🚀 Posibles mejoras



\- Inclinar al dinosaurio automáticamente al tomar las curvas (efecto de vuelo realista).

\- Hacer que el esqueleto gire para mirar al dinosaurio.

\- Soportar varias animaciones por modelo y permitir elegir cuál reproducir.

\- Dibujar sombras (\*shadow mapping\*).

\- Dividir el código en varios archivos (`Shader`, `Model`, `Bezier`, `Camera`).



\---



\## 📝 Licencia y créditos



Proyecto académico desarrollado por \*\*Karol Daniela Sánchez Pineda\*\* (código \*\*601-4352\*\*).

Los modelos GLTF pertenecen a sus respectivos autores.

