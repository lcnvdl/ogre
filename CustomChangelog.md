# CustomChangelog

Cambios propios de este fork (`origin` = `lcnvdl/ogre`) respecto de Ogre oficial (`upstream` = `OGRECave/ogre`). Sirve para revisar qué hay que conservar o adaptar al traer cambios de `upstream`.

- Base de `upstream`: `f6301a1b8` (2026-12-07, "Docs: drop pimpl suggestion"), traída en la rama `upstream-merge-2026-12` (331 commits; conflictos en `CMake/Dependencies.cmake`, `OgreFont.cpp` y `FFPLib_Fog.glsl`, resueltos conservando lo de Argon sobre los helpers `ogre_download_dependency`/`ogre_build_dependency`; trae Assimp 6.0.6). Bases anteriores: `10d76cd8c` (merge `dffa23f3f`), `68782dcd4` (merge `031959d42`) y `0420e6ba5`.
- Las actualizaciones se hacen con merge, no con rebase: los commits del fork ya están en `origin` y un rebase obligaría a hacer force push.
- Quien usa el fork: ArgonGameEngine (C#, bindings SWIG de `Components/Csharp`). Un cambio de API pública obliga a recompilar todo, regenerar los bindings (`build/csharp`) y copiarlos a Argon.

## Al actualizar desde upstream

1. `git fetch upstream` y `git merge --no-ff upstream/master`, resolviendo conflictos con esta lista a mano. Actualizar la base de arriba.
2. Revisar que cada punto de abajo siga presente y compile; si upstream resolvió lo mismo, borrar el punto.
3. Compilar (`build-release.bat`), regenerar los bindings y desplegar en Argon (`update-ogre-binaries.bat` y los `.cs` de `build/csharp` a `OgreBindings/`, reaplicando el ajuste `LPUTF8Str` de `BitesPINVOKE.cs` que documenta el `AGENTS.md` de Argon). `update-ogre-binaries.bat` no copia los `*.cfg`, porque Argon usa los suyos.

## Cambios

### Main/Bites: archivo de configuración elegible (`17c749590`)
- `Root::getConfigFileName()` y `Root::deleteConfig()`.
- `ApplicationContextBase::setConfigFileName()`, `getConfigFileName()` y `getConfigFilePath()`; `createRoot()` los usa en lugar de un `ogre.cfg` fijo.
- `OgreRoot.cpp` es el archivo con más riesgo de conflicto: upstream lo tocó en `d576e79c4` y `68782dcd4` (`saveConfig` con `_openFileStream`, `restoreConfig` en iOS), y el merge entró sin conflictos.

### Bites: `ApplicationContextBase::showConfigDialog` (`323d1ca54`)
- Permite volver a mostrar el diálogo de configuración de Ogre.

### D3D11: `setFullscreen` síncrono (`fab0c1b8a`)
- `D3D11RenderWindowHwnd::setFullscreen` aplica estilo, `SetFullscreenState`, `ResizeTarget` y `ResizeBuffers` en orden en el momento, en vez de dejar el cambio a medias para `_beginUpdate`.
- (`43679be3c` intentó conservar la frecuencia del escritorio al entrar en pantalla completa y se revirtió en `ff3db57d8`.)

### D3D11: sin Alt+Enter de DXGI (`551f9e49f`)
- `MakeWindowAssociation(hwnd, DXGI_MWA_NO_ALT_ENTER)` al crear la ventana y en `notifyDeviceRestored` (antes `0`). DXGI ponía la swap chain en pantalla completa exclusiva por su cuenta: con GPU híbridas en el monitor de la otra GPU y sin redimensionar los buffers. Cada aplicación decide qué hace Alt+Enter.

### D3D11: restaurar la ventana al salir de pantalla completa (`551f9e49f`)
- `_saveWindowedState()` / `_restoreWindowedState()` guardan estilo, estilo extendido y rectángulo de la ventana antes de entrar y los restauran al salir (también en ventanas externas, como la de SDL, que antes quedaban sin marco y centradas en otro monitor).
- `adjustWindow()` usa el estilo real de la ventana (`GetWindowLong`) cuando existe; `mWindowedWinStyle` solo se rellena para ventanas creadas por Ogre.

### Main + render systems: `RenderWindow::setFullscreenMode` (modos de pantalla completa estilo Unity) (`551f9e49f`)
- `RenderWindow::FullscreenMode { FSM_WINDOWED, FSM_EXCLUSIVE, FSM_BORDERLESS }`, `virtual setFullscreenMode(mode, width, height)` y `getFullscreenMode()`; nuevo miembro protegido `mIsBorderlessFullScreen`. Cambia el ABI de `RenderWindow`: hay que recompilar todo y regenerar los bindings.
- Por defecto `setFullscreenMode` llama a `setFullscreen(mode != FSM_WINDOWED, ...)`, así que los render systems sin implementación propia tratan el modo sin bordes como pantalla completa normal: D3D9 (no se compila en este build, su pantalla completa depende de resetear el dispositivo), Vulkan (no implementa `setFullscreen`), Metal, Tiny.
- D3D11 (`D3D11RenderWindowHwnd`): sin bordes = ventana popup del tamaño del monitor de la ventana, sin `SetFullscreenState` (la composición del escritorio presenta en cualquier GPU). `_beginUpdate`, `_finishSwitchingFullscreen`, `setActive`, `_destroySwapChain`, `_createSwapChain`, `getVBlankMissCount` y `_resizeSwapChainBuffers` solo sincronizan DXGI en modo exclusivo. `setFullscreen` delega en `setFullscreenMode`. Compilado y probado en Argon (Pong, 2026-10-13): los tres modos, ida y vuelta, perder el foco en sin bordes y Alt+Enter ignorado.
- GL/GL3+ en Windows (`GLSupport` `Win32Window`): sin bordes con `enterBorderlessFullscreen()` / `leaveBorderlessFullscreen()`, sin `ChangeDisplaySettingsEx`; `setActive` y `destroy` solo restauran el modo de video si era exclusivo. Compilado.
- GLX y EGL (`GLXWindow`, `EGLWindow`, que cubre X11/Wayland/Android/Emscripten): sin bordes = estado fullscreen del gestor de ventanas sin `switchMode`. Compilado en Linux (X11, 2026-10-17), sin probar.
- macOS (`CocoaWindow`): su pantalla completa ya es una ventana sin bordes; `setFullscreenMode` informa `FSM_BORDERLESS`. Sin compilar.

### D3D11: cambiar el tamaño de la ventana sin moverla de lugar (`022384037`)
- `D3D11RenderWindowHwnd::_restoreWindowedState` mantiene el centro del rectángulo guardado en vez de su esquina superior izquierda, y limita la ventana al área de trabajo de su monitor. Antes, un cambio de tamaño en modo ventana (por ejemplo, de 800×600 a 1280×720 con `setFullscreenMode(FSM_WINDOWED, w, h)`) hacía crecer la ventana hacia abajo a la derecha. Al salir de pantalla completa el tamaño no cambia, así que la ventana vuelve exactamente a donde estaba.
- Solo cambia `OgreD3D11RenderWindow.cpp` (sin cambios de API): basta con recompilar `RenderSystem_Direct3D11` y copiar la DLL. GL (`Win32Window`) ya centraba la ventana en ese caso. Probado en Argon (StarDelivery, 2026-10-14).

### Bites: `ApplicationContextBase::raiseWindow` (`6f48bda36`)
- Con SDL < 2.0.22 (Ubuntu 22.04 trae 2.0.20) `SDL_HINT_FORCE_RAISEWINDOW` no existe: `#ifndef` y solo `SDL_RaiseWindow` (el hint solo importa en Windows).
- `virtual raiseWindow(NativeWindowType*)` (vacío en la base) y la sobrecarga `raiseWindow()` sobre `mWindows[0]`, como `setWindowGrab`. Trae la ventana al frente y le da el foco.
- `ApplicationContextSDL` lo implementa con `SDL_RaiseWindow` activando `SDL_HINT_FORCE_RAISEWINDOW` solo durante la llamada (y restaurando el valor anterior): sin el hint, Windows solo hace parpadear el botón de la barra de tareas si otro proceso tiene el foco. Qt no lo implementa.
- Argon lo llama al terminar el primer frame si la ventana está en modo ventana, porque a veces arrancaba detrás de otras ventanas.
- SWIG no regenera los bindings de Bites al cambiar solo el header: hubo que tocar `Components/Bites/include/OgreBites.i` antes de compilar.

### Bites: ventana oculta con el parámetro `hidden` (`OgreApplicationContextSDL.cpp`)
- `ApplicationContextSDL::createWindow` agrega `SDL_WINDOW_HIDDEN` si `miscParams["hidden"]` es verdadero. La ventana nunca se muestra, pero se renderiza igual y `writeContentsToFile` la captura (probado con GL3+ en X11). Ogre ignora `setHidden` en las ventanas externas, como la de SDL, así que el flag tiene que ir al crearla.
- Argon lo pide en los tests E2E (`ArgonApplication.createWindow`, que es un director de SWIG). Solo cambia un `.cpp`: no hace falta regenerar los bindings.

### Main: archivo `Callback` para leer recursos a través del host (`657ed2305`)
- Se compila siempre: la opción CMake `OGRE_ARGON_VFS` y la constante `USE_ARGON_VFS` (`OgreBuildSettings.h`, `Ogre.i`) existieron mientras Argon podía volver al `FileSystem` y se quitaron el 2026-10-20 (fase 4 de "recursos a demanda" de Argon). Los bindings ya no exponen `USE_ARGON_VFS`. Un build ya configurado con la opción la ignora (CMake avisa de una variable sin usar).
- `OgreCallbackArchive.h`/`.cpp` (nuevos): `CallbackArchiveFactory` (tipo `"Callback"`) y, privados en el `.cpp`, `CallbackArchive` y `CallbackDataStream`. Los archivos los entrega la aplicación con una tabla `CallbackArchiveFunctions` de punteros a función (`open`, `read`, `seek`, `tell`, `getLength`, `close`, `exists`, `list`); el `DataStream` pide los bytes a medida que Ogre los lee. Es genérico: no sabe nada de Argon ni de cifrado.
- El nombre del archivo (`addResourceLocation(nombre, "Callback", grupo)`) es una carpeta relativa a la raíz del host (`"."` es la raíz); a las callbacks llegan rutas UTF-8 con `/`. `find`/`list` siguen las reglas de `FileSystemArchive` (carpeta opcional en el patrón, máscara sobre el nombre base, sin distinguir mayúsculas) y se recalculan en cada llamada, sin caché. Las carpetas se deducen de las rutas de los archivos. `getModifiedTime` devuelve 0.
- `CallbackArchiveFactory::registerFunctions(void*)` (en C#, `IntPtr`) copia la tabla y registra el factory en `ArchiveManager`; hay que llamarlo después de crear `Root`.
- Lo usa Argon (fase 2 de "recursos a demanda") para que Ogre lea los recursos del juego por el VFS del motor.

### Csharp: bindings sin compilador de C# (Linux)
- `Components/Csharp/CMakeLists.txt`: fuera de MSVC, si no encuentra `mcs` (Mono) ya no apaga el componente; genera igual los `.cs` y `libOgre.so` y solo omite `Ogre.dll` (y su install). Argon compila los `.cs` con .NET 8, así que no necesita Mono.

### Bites: fondo del diálogo de configuración GLX en instalaciones reubicables (Linux)
- `OgreGLXConfigDialog.cpp`: `CreateBackdrop` busca primero `GLX_backdrop.png` junto al ejecutable (`/proc/self/exe`) y después en `OGRE_MEDIA_DIR "/../"`, una ruta absoluta fija al compilar (`/usr/local/share/OGRE-14.6`) que no existe si Ogre no se instaló ahí. Argon copia la imagen a `OgreBinariesLinux/`.
- Si no encuentra la imagen, el formulario usa un fondo blanco (`XtNbackground`) en vez de un pixmap `None`, que dejaba la ventana sin pintar (se veía lo que había detrás). Compilado en Linux (X11, 2026-10-17).

### Deps: Assimp estático también en Linux (`CMake/Dependencies.cmake`)
- Ogre compilaba Assimp 6.0.5 estático solo con `MSVC OR MINGW OR SKBUILD`; en Linux `Codec_Assimp.so` enlazaba el `libassimp.so.5` del sistema (5.2 en Ubuntu 22.04), que el juego distribuido no lleva. Ahora lo compila en todas las plataformas salvo Android, Emscripten e iOS (zlib sigue solo en Windows).
- `-DASSIMP_BUILD_ZLIB=ON`: Assimp usa su zlib y su minizip; los `.a` del sistema no tienen `-fPIC` y no se pueden enlazar en una `.so` ("relocation R_X86_64_PC32 ... recompile with -fPIC"). En Windows ya era el valor por defecto.
- El bloque de dependencias solo corre si `build/Dependencies` no existe: en un build existente hay que compilar Assimp a mano con los mismos parámetros y reconfigurar con `-Dassimp_DIR=build/Dependencies/lib/cmake/assimp-6.0` (ver `Docs/Forja Games/instrucciones-linux.txt`). `Codec_Assimp.so` pasa de 160 KB a 12 MB y ya no tiene dependencias fuera de Ogre. Probado con Starship en Argon (2026-10-17).

### Deps: SDL2 estático dentro de OgreBites en Linux (`CMake/Dependencies.cmake`, `Components/Bites/CMakeLists.txt`)
- En Linux `OgreBites` enlazaba el `libSDL2-2.0.so.0` del sistema (2.0.20 en Ubuntu 22.04), que falta en una instalación mínima y cuyo paquete arrastra Wayland, PulseAudio, `libdecor`, `libxkbcommon`, etc. Ahora `Dependencies.cmake` compila SDL 2.32.10 estático con `-fPIC` (`SDL_SHARED=FALSE`, `SDL_STATIC_PIC=TRUE`) fuera de Windows, macOS, Android y Emscripten (en Windows sigue siendo una DLL).
- Solo lo que usa Bites: video X11, eventos, joystick, game controller, haptic, HIDAPI y sensores. Sin audio, sin el renderer 2D y sin Wayland, KMSDRM, Vulkan, RPi, Vivante ni offscreen (Ogre usa GLX/EGL sobre X11: con el driver Wayland de SDL Ogre no podría engancharse a la ventana). X11 y sus extensiones, D-Bus, IBus y udev se siguen cargando con `dlopen` en tiempo de ejecución, como hace SDL por defecto.
- `Components/Bites/CMakeLists.txt` enlaza `SDL2::SDL2-static` con `$<LINK_LIBRARY:WHOLE_ARCHIVE,...>` (CMake 3.24 o posterior) cuando el SDL encontrado es el de `build/Dependencies`. Así `libOgreBites.so` exporta todas las funciones `SDL_*` (también las que Bites no usa) y la aplicación las toma de ahí: Argon carga `libOgreBites.so.14.6` con `NativeLibrary` en lugar de `libSDL2-2.0.so.0`. Si se usara el SDL del sistema, enlaza como antes.
- `libOgreBites.so` pasa de 480 KB a 2,4 MB y sus dependencias son solo `libX11` y las de Ogre.
- En un build existente (`build/Dependencies` ya existe) hay que compilar SDL a mano con los mismos parámetros y reconfigurar con `-DSDL2_DIR=build/Dependencies/lib/cmake/SDL2` (ver `Docs/Forja Games/instrucciones-linux.txt`). Probado en Argon (ventana, teclado, mouse, pantalla completa, portapapeles y un mando Xbox 360 virtual por `uinput`, 2026-12-05).

### Bites: diálogo de configuración GLX como módulo aparte (`Components/Bites`)
- `OgreGLXConfigDialog.cpp` ya no se compila dentro de `OgreBites` (salvo con `OGRE_STATIC`): es el módulo `libOgreBitesGLXConfigDialog.so`, que enlaza `libXaw` y `libXt` y exporta `createOgreBitesGLXConfigDialog()`. `OgreBites::getNativeConfigDialog()` lo carga con `dlopen` desde la carpeta de `libOgreBites` (`dladdr`) la primera vez que se pide el diálogo. Si no puede (falta el módulo, `libXaw` o `libXt`), escribe un warning en el log y devuelve `NULL`, así que `Root::showConfigDialog` elige el primer render system con sus valores por defecto.
- Así `libXaw` y `libXt`, que faltan en una instalación mínima, solo hacen falta para mostrar el diálogo, no para arrancar. Argon solo lo muestra con `alwaysShowConfigDialog`.

### Deps: Assimp en Android (`CMake/Dependencies.cmake`)
- El bloque de Assimp ya no excluye Android. Ahí se compila solo con los importadores glTF, OBJ y FBX (`ASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT=OFF`), que son los formatos que Argon acepta en Android; en escritorio siguen todos. Con `OGRE_BUILD_PLUGIN_ASSIMP=ON`, el `StaticPluginLoader` de Bites registra `AssimpPlugin` sin más cambios.
- `csharp/libOgre.so` (sin símbolos) pasa de 12,6 MB a 14,5 MB, sin dependencias nuevas y con la alineación de 16 KB. Probado en Argon con ShadowSpike (glTF), Starship (OBJ) y HorrorRoomGame en un Moto g75 (2026-10-22).

### Csharp/Bites: bindings de C# para Android (`0c25ed5c2`)
- `CMakeLists.txt`: `OGRE_BUILD_COMPONENT_CSHARP` se puede activar en Android aunque `OGRE_STATIC` esté forzado (`"NOT OGRE_STATIC OR ANDROID"`, igual que Java). Todo queda dentro de `csharp/libOgre.so`, y Bites carga los plugins con su `StaticPluginLoader`.
- `Components/Csharp/CMakeLists.txt`: en Android pasa `-D__ANDROID__` a SWIG (para que Bites envuelva `ApplicationContextAndroid`) y enlaza `cpufeatures` del NDK, que `OgreMain` necesita.
- `OgreMain/include/Ogre.i`: los bloques JNI de Android (`JNI_OnLoad`, `OgreJNIGetEnv`, `_notifySurfaceCreated(jobject)`) quedan solo para `SWIGJAVA`; en C# se usan las versiones con `void*` (`IntPtr`) de `RenderWindow`.
- `Components/Bites/include/OgreBites.i`: en C#, `initAppForAndroid(void* assetManager, void* window)` recibe el `AAssetManager*` y el `ANativeWindow*` que el host obtiene con `AAssetManager_fromJava`/`ANativeWindow_fromSurface`. La versión con `jobject` queda para Java.
- Sin efecto en escritorio: `__ANDROID__` no está definido y las condiciones nuevas solo aplican con `ANDROID`. Pasos de build en `Docs/Forja Games/instrucciones-android.txt`. Compilado con el NDK r27d (2026-10-18), sin probar en un dispositivo todavía.

### Overlay: recorte de hijos con scissor (`clipChildren`)
- `OverlayContainer::setClipChildren(bool)`/`getClipChildren()` (por defecto `false`): los descendientes se dibujan solo dentro del rectángulo del contenedor. Los contenedores anidados que recortan intersectan sus regiones (`_getChildrenScissorRegion`).
- `OverlayElement` guarda la región heredada (`mScissorRegion`, `mScissorEnabled`, calculadas en `_updateFromParent`) y sobrescribe `Renderable::preRender`/`postRender`: activa `setScissorTest` con la región pasada por la transformación del `Overlay` (escala y scroll) a píxeles del viewport, y no dibuja el elemento si queda vacía. Sin contenedores que recorten no cambia nada.
- `OgreOverlay.i` ignora `preRender`/`postRender` de `OverlayElement`: en C# `Renderable` no es su base (herencia simple) y SWIG generaba un `override` inválido.
- Cambia el layout de `OverlayElement`: hay que recompilar todo lo que use el overlay (Bites). Lo usa Argon para `clipChildren` y `ScrollRect`. Probado en Windows con D3D11 (2026-11-08); Linux y Android sin recompilar todavía.

### Overlay: rotación de elementos e insets de recorte
- `OverlayElement::setRotation(radianes, pivotLeft, pivotTop)`: rota el elemento y sus descendientes en sentido antihorario alrededor de un pivote, relativo al origen del padre y en la métrica del elemento. Lo aplica `getWorldTransforms`, así que vale para paneles y texto. `_updateFromParent` acumula la rotación de los ancestros en `mDerivedRotation`, en clip space, corrigiendo la proporción del viewport para que el elemento no se deforme. Sin rotación en la cadena, el camino no cambia.
- `OverlayContainer::setClipInsets(left, top, right, bottom)`: achica el rectángulo con el que `setClipChildren` recorta a los descendientes, para contenedores que dibujan fuera de su área lógica (Argon lo usa con las sombras de UI).
- El scissor de `clipChildren` sigue siendo un rectángulo sin rotar. Cambia el layout de `OverlayElement`: hay que recompilar todo lo que use el overlay (Bites). Linux y Android sin recompilar todavía.

### Overlay: hermanos en el orden en que se encolan (`OgreOverlayElement.h/.cpp`, `OgreOverlayManager.cpp`)
- Los elementos con el mismo z-order (la profundidad en el árbol) comparten la prioridad de la cola, y el orden de transparentes (`DistanceSortDescendingLess`) desempata la profundidad por el hash del pass. Como `getSquaredViewDepth` valía `10000 - zOrder` para todos, dos hermanos con materiales distintos se dibujaban en el orden de sus hashes, no en el de los hijos del contenedor.
- `OverlayElement::_updateRenderQueue` guarda en `mQueueOrder` un contador estático (`msNextQueueOrder`) y `getSquaredViewDepth` devuelve `-mQueueOrder`, así que, dentro de una misma prioridad, se dibuja primero lo que se encoló primero. `OverlayManager::_queueOverlaysForRendering` reinicia el contador con `OverlayElement::_resetQueueOrder()` antes de cada viewport. El z-order sigue mandando entre profundidades distintas.
- Los hijos de un contenedor se encolan en el orden de `mChildren` (un `std::map` por nombre): Argon nombra los elementos con el handle rellenado con ceros para que ese orden sea el de creación.
- Cambia el layout de `OverlayElement`: hay que recompilar todo lo que use el overlay (Bites) y regenerar SWIG. Lo usa Argon para que los hermanos de un `Canvas` se dibujen en orden de creación. Linux y Android sin recompilar todavía.

### Overlay: alto de celda de las fuentes TrueType (`OgreFont.cpp`)
- En la rama sin FreeType, `_prepareFont` calculaba la celda como `alto del glifo más alto * 1.125`, pero `_loadGlyphs` escribe cada glifo desde `mTtfMaxBearingY + r.top`. Las colas (`g`, `j`, `y`, `@`) se pasaban de la celda: salían recortadas y se pintaban en el separador y en la fila siguiente del atlas, lo que se veía como trazos sueltos encima de otras letras.
- Ahora la celda mide como mínimo `mTtfMaxBearingY + max_descent`. A igual alto de carácter, las fuentes cuya celda crece se ven hasta un 10 % más chicas (Roboto Slab Bold a 64 pt pasa de 97 a 101 texels; Exo2 a 32 pt, de 47 a 52).
- La rama FreeType (Linux, Android) tenía el mismo problema con su fórmula `2 * rows - bearingY`: ahora también toma como mínimo `mTtfMaxBearingY + max_descent`, con `max_descent = rows - bearingY`.
- Upstream (`5035ac25c`) cambió la rama stb a `r.height() + r.bottom`, que copia la fórmula de FreeType y tampoco garantiza que entren las colas. Al traerlo se conservó la versión del fork (`r.height() * 1.125` con el mínimo de arriba), para que en Windows las fuentes no cambien de tamaño.
- La rama FreeType no cambia. Probado en Windows con D3D11 (2026-11-08).

### Assimp: archivos con solo armadura y clips (`AssimpLoader.cpp`)
- `grabBoneNamesFromAnimations`: si la escena no tiene mallas pero sí animaciones (los FBX de Mixamo "without skin"), los nodos animados y sus descendientes pasan a ser los huesos, con la transformación de los nodos como pose de reposo. Antes no se creaba esqueleto ni se leían los clips. Las escenas con mallas no cambian.
- `AI_CONFIG_IMPORT_FBX_PRESERVE_PIVOTS = false` para todos los FBX: sin eso Assimp intercala nodos `<hueso>_$AssimpFbx$_*` entre los huesos y les pone las pistas de animación.
- No cambia la API pública (solo un método privado nuevo): basta con recompilar `Codec_Assimp` y copiar la DLL. Argon lo usa para los clips de otro archivo (`ExternalAnimationClipLibrary`). Compilado y probado en Windows (2026-11-17); falta compilar Linux y Android.

### Deps: Assimp, rotaciones FBX por el camino corto (`CMake/Utils/PatchAssimp.cmake`)
- `FBXConverter::GetRotationKeyframeList` de Assimp 6.0.5 toma las curvas Euler literales: si dos keys seguidos difieren en 180° o más (177° → -179°, la misma orientación a 4° de distancia), inserta keys cada 179° para reproducir el giro largo. Los keys insertados son cuaterniones válidos, así que Ogre los recorre y el hueso da casi una vuelta entera entre los dos keys (la pierna de `HumanM@Walk01_Forward.fbx` de Kevin Iglesias).
- `PatchAssimp.cmake` desenvuelve cada key a menos de 180° del anterior (`vc -= 360 * round((vc - vp) / 360)`), lo que no cambia la orientación de ningún key y deja sin saltos que subdividir. `Dependencies.cmake` lo aplica después de descomprimir Assimp; es idempotente y falla si no encuentra el texto a reemplazar (otra versión de Assimp).
- Efecto colateral: una curva que gira a propósito más de 180° entre dos keys seguidos ya no gira (mismo criterio que "Resample Curves" de Unity).
- En un build existente: `cmake -DASSIMP_SOURCE_DIR=build/assimp-6.0.5 -P CMake/Utils/PatchAssimp.cmake`, `cmake --build build/assimp-6.0.5 --target install --config Release` y recompilar `Codec_Assimp`. Probado en Windows (2026-11-17): en `B-thigh.L/R` del clip de caminata, de 27 a 25 keys de rotación y el paso máximo entre keys de 179° a 15°. Falta Linux y Android.

### Assimp: pesos de marcador en huesos sin influencias (`AssimpLoader.cpp`)
- El importador glTF de Assimp le da a cada hueso sin pesos uno de marcador (vértice 0, peso 0). `createSubMesh` los copiaba como asignaciones, así que el vértice 0 podía superar las 4 y `Mesh::_rationaliseBoneAssignments` avisaba `more than 4 bone assignments` aunque el modelo cumpliera el límite.
- Ahora se ignoran los pesos no positivos. Probado en Windows con D3D11 (2026-11-09) con `Character_Old_Lady_01.glb`, que deja de avisar, y con una copia con 5 influencias reales en un vértice, que sigue avisando; Linux y Android sin recompilar todavía.

### Terrain: ambiente hemisférico (`OgreTerrainRTShaderSRS.cpp`, `Media/Terrain/TerrainSurface.glsl`)
- `TerrainSurface::createCpuSubPrograms` llama a `applyHemisphereAmbient(normal, viewMatrix, derivedAmbient, outDiffuse)` en la etapa `FFP_PS_COLOUR_BEGIN + 2`, después de la iluminación por píxel, para escalar el ambiente plano de la escena según la componente vertical de la normal (cielo arriba, suelo de costado o abajo).
- En `Media/Terrain/TerrainSurface.glsl` del fork los factores `TERRAIN_AMBIENT_SKY` y `TERRAIN_AMBIENT_GROUND` valen 1 (sin cambio visible); Argon usa su propia copia del archivo con valores reales. Un `TerrainSurface.glsl` sin la función no compila con este cambio.
- No cambia la API pública: basta con recompilar `OgreTerrain` y copiar la DLL. Probado en Windows con D3D11 (2026-11-21); Linux compilado; Android compilado (2026-12-22), sin probar en el teléfono.

### Media: niebla con inicio y opacidad máxima (`Media/RTShaderLib/FFPLib_Fog.glsl`)
- En los modos exponenciales, `FFP_FogFactor` cuenta la distancia desde `fogParams.y` (el inicio lineal, que Ogre ignoraba en esos modos), así lo cercano queda sin niebla.
- `FFP_PixelFog` limita la cantidad de niebla con el alfa del color de niebla (Argon guarda ahí la opacidad máxima) y mezcla solo el RGB: conserva el alfa del color base en vez de llevarlo al alfa de la niebla.
- Es la misma copia que `OgreMedia/RTShaderLib` de Argon (`UpdateBinaries.bat` la copia del fork) y la misma curva que `ArgonFog.glsl` de Argon. No hay que recompilar nada. Probado en Windows con D3D11 (2026-11-26); Linux y Android sin probar.

### Terrain: alfa opaco (`OgreTerrainRTShaderSRS.cpp`)
- En `FFP_PS_TEXTURING`, `outDiffuse` se multiplicaba por `diffuseSpec` con las cuatro componentes, y el alfa de `diffuseSpec` es el mapa especular de las capas. El terreno escribía ese especular en el alfa de la escena; Argon usa un alfa menor que 0,1 para marcar el pasto, y su GTAO/SSAO salteaba el terreno y no lo usaba como oclusor. Ahora se multiplica solo `xyz` y el alfa queda en 1. El especular sigue llegando por la etapa de `TVC_SPECULAR`.
- No cambia la API pública: basta con recompilar `OgreTerrain` y copiar la DLL. Linux compilado; Android compilado (2026-12-22), sin probar en el teléfono.

### Main: casters lejanos hacia la luz en las cascadas estables (`OgreShadowCameraSetupStableCSM.h/.cpp`)
- `StableCSMShadowCameraSetup::setCasterExtrusion(distance)` (0 por defecto, sin cambios) extiende la cámara de culling de cada cascada esa distancia hacia la luz. La cámara de sombra se aleja de la cascada solo medio rango de clip de la luz, así que con un sol bajo los casters altos más lejos quedaban afuera, y como la cascada sigue a la dirección de la vista, su sombra aparecía o desaparecía al girar la cámara. Los casters de más allá del near plane se aplastan contra él: Ogre activa el depth clamp del render system para las direccionales, y Argon también lo hace en sus vertex programs de caster para GLES.
- El rango de profundidad de cada cascada es el mayor entre el rango de clip de la luz y el diámetro de su esfera: con FOV anchos, la esfera de la última cascada superaba el rango y su lado lejano quedaba fuera del mapa.
- Cambia la API pública: hay que recompilar y regenerar SWIG. Linux recompilado (2026-12-08); Windows y Android sin recompilar todavía.

### Main: cascadas estables (`OgreShadowCameraSetupStableCSM.h/.cpp`, `OgreShadowCameraSetupPSSM.cpp`, `Ogre.h`, `Ogre.i`)
- `StableCSMShadowCameraSetup` pasa del sample `Samples/CSMShadows` a OgreMain y deriva de `PSSMShadowCameraSetup` en lugar de `DefaultShadowCameraSetup`, así el RTSS y el terreno (`SM2Profile::setReceiveDynamicShadowsPSSM`) leen sus cortes con la API de siempre. Cada cascada de una luz direccional se ajusta a la esfera que envuelve su tramo del frustum y se alinea a la grilla de texels: el mapa no depende de lo que se vio en el frame anterior y sus bordes no tiemblan al mover la cámara. Las demás luces usan la proyección de `DefaultShadowCameraSetup`.
- Respecto del sample: el ancho del frustum usa `tan(fovY / 2) * aspect` (el sample usaba `tan(fovY / 2 * aspect)`, que con FOV ancho agranda la esfera de más) y el far de la cámara de sombra se fija después de inventarlo cuando la luz no tiene `shadowFarClipDistance`. Los cortes se calculan con los de PSSM (`calculateSplitPoints`/`setSplitPoints`); el sample arma los suyos.
- `PSSMShadowCameraSetup::calculateSplitPoints` y `setSplitPoints` aceptan un solo corte (antes pedían al menos 2), para usar la misma clase con una cascada. El RTSS ya soportaba un solo mapa.
- Cada cascada recorta los casters con su propia caja: el renderer de sombras recorta con una cámara de culling propia que cubre el doble de `shadowFarDistance` para todas las cascadas, así que cada una dibujaba los casters de las demás. Esa cámara cuelga del mismo nodo que la de sombra, y `getShadowCameraForCascade` le copia la proyección ortográfica, la ventana y el near/far de la cascada. En Walkers (vista con `player-view 290 11.610`): 1208 batches de sombra por frame sin el recorte.
- `%extend` `ShadowCameraSetup::asStableCSM()` en los bindings, igual que `asPSSM()`.
- Reemplaza los parches de sombras anteriores (recorte por cascada, máscaras y caché de cascadas, foco con `receiverBB`, cortes del SceneManager en el terreno y el lector con el formato de Argon en `SGXLib_IntegratedPSSM.glsl`), que volvieron a la versión de upstream (2026-12-05). Cambia la API pública: hay que recompilar todo y regenerar SWIG. Linux y Android sin recompilar todavía.

### Bindings: `ShadowCameraSetup::asPSSM()` (`Ogre.i`)
- `PSSMShadowCameraSetup::create()` devuelve un `ShadowCameraSetupPtr`, y en C# no había forma de llegar a `calculateSplitPoints`, `setOptimalAdjustFactor` o `setSplitPadding` (el constructor del wrapper es `internal`). Un `%extend` agrega `asPSSM()`, un `dynamic_cast` que devuelve un wrapper sin dueño (el `ShadowCameraSetupPtr` mantiene vivo el objeto) o `null`.
- Solo cambia el wrapper SWIG. Lo usa Argon para las sombras en cascada de las luces direccionales. Linux y Android sin recompilar todavía.

### Bindings: `TerrainGlobalOptions::getDefaultSM2Profile()` (`OgreTerrain.i`)
- `getDefaultMaterialGenerator` devuelve un `TerrainMaterialGeneratorPtr` que SWIG no envuelve, así que desde C# no se llegaba al perfil `SM2Profile` para llamar `setReceiveDynamicShadowsPSSM`. Sin eso, el terreno oficial no recibe sombras (antes lo resolvía el parche que leía los cortes del `SceneManager`, revertido con las cascadas estables). Un `%extend` devuelve el perfil activo del generador por defecto (sin dueño) o `null`.
- Solo cambia el wrapper SWIG. Linux y Android sin recompilar todavía.

### Media: `texture2DLod` en GLSL 1.10 con Mesa (`Media/Main/GLSL_GL3Support.glsl`)
- Los shaders sin `#version` se compilan como GLSL 1.10, donde `texture2DLod`/`textureCubeLod` no existen en un fragment shader. El driver de NVIDIA los acepta igual, pero Mesa (Intel, AMD, `llvmpipe`) no compila el shader. Para los fragment shaders de GL de escritorio con `__VERSION__ < 130` se habilita `GL_ARB_shader_texture_lod`, que las agrega. GLES y Vulkan no cambian.
- Probado en Linux con `llvmpipe` (Docker con Xvfb) y con NVIDIA (2026-11-27). Lo usa Argon en su material estándar, la UI y los post-efectos.

### Terrain: affector de colisiones de partículas (`OgreParticleCollisionAffector.h/.cpp`, `OgreTerrain.cpp`, `OgreTerrain.i`)
- Affector nuevo `Collision` (`ParticleCollisionAffector`): las partículas chocan con un plano (en el espacio del nodo padre; en espacio World se transforma cada frame, así que sigue al nodo) y con los `Terrain` cargados (solo `ALIGN_X_Z`), con `bounce`, `dampen`, `lifetime_loss`, `min_kill_speed` y `radius`, como el módulo Collision de Unity. A diferencia de `DeflectorPlane`, mira dónde queda la partícula después del movimiento del frame y empuja afuera las que ya están del otro lado, así que una partícula apoyada no atraviesa la superficie.
- Va en el componente Terrain porque lee `Ogre::Terrain`: cada `Terrain` se registra en el constructor y se quita en el destructor. La fábrica es estática (no la borra nadie) y se registra con `ParticleCollisionAffector::registerFactory()`, expuesto en `OgreTerrain.i`.
- API nueva en el componente Terrain y en los bindings: hay que recompilar y regenerar SWIG. Lo usa Argon para `collision` en `ParticleEffect.Define`. Probado en Linux (GL3+); Android compilado; Windows sin recompilar todavía.

### Terrain: desvío al azar y rangos en el affector `Collision` (`OgreParticleCollisionAffector.h/.cpp`)
- `scatter` (grados): en cada rebote, gira la velocidad reflejada alrededor de la normal un ángulo al azar de hasta ese valor, como una superficie rugosa. No se aplica a las partículas apoyadas o que se deslizan, que chocan en cada frame.
- `bounce_min`/`bounce_max` y `dampen_min`/`dampen_max`: se sortea un valor en cada choque. `bounce` y `dampen` fijan el mínimo y el máximo juntos.
- API nueva en los bindings: hay que recompilar y regenerar SWIG. Lo usa Argon para `collision.scatter` y los rangos de `bounce`/`dampen`. Probado en Linux (GL3+); Windows y Android sin recompilar.

### ParticleFX: affector de ruido suave (`OgreNoiseAffector.h/.cpp`, `OgreNoiseAffectorFactory.h`, `OgreParticleFXPlugin.cpp`)
- Affector nuevo `Noise` (`NoiseAffector`): mueve las partículas por un campo de curl noise (rotor de tres canales de value noise 3D con derivadas analíticas), con `strength`, `frequency` y `scroll_speed`, como el módulo Noise de Unity. Desplaza la posición sin tocar la dirección, así que el movimiento es continuo (a diferencia de `DirectionRandomiser`) y las partículas no se amontonan.
- Lo registra el plugin ParticleFX, así que no hay API nueva en los bindings. Lo usa Argon para `noise` en `ParticleEffect.Define`.

### Bindings: `std::set` con SWIG 4.0.0 (`Ogre.i`, `OgreRTShader.i`)
- Upstream (`42ad27101`) envuelve como `%template` los `std::set` de punteros y de `unsigned short` (`TrackHandleList`, `UniqueTextureSet`, `EntitySet`, `PassSet`, `SubRenderStateSet`). El `std_set.i` de C# de SWIG 4.0.0, la versión que Argon fija en Windows y Linux, genera `ICollection<T>.Add(string)` para cualquier `T`, y esos `.cs` no compilan. Quedan protegidos con `#if !defined(SWIGCSHARP) || SWIG_VERSION >= 0x040002`, así que en C# siguen como tipos opacos (`SWIGTYPE_p_std__setT_...`). `StringSet` no cambia.
- Al regenerar, SWIG no borra los `.cs` viejos de `build/csharp`: si quedaron `EntitySet.cs` y compañía de un intento anterior, borrar `build/csharp/*.cs` y los `*_wrap.cxx` antes de `RebuildOgre`.

### Main: objetos ocultos fuera del recorrido de la escena (`OgreRenderQueue.cpp`)
- `RenderQueue::processVisibleObject` devuelve de entrada si el objeto está oculto (`getVisible()`), antes de `getReceivesShadows` (que recorre todos sus renderables y materiales) y de `_notifyCurrentCamera` (LOD). El `isVisible()` de abajo lo descartaba igual, pero ese trabajo se pagaba por cada objeto oculto en cada cámara y cada cascada de sombra. En `Examples/OpenWorld` de Argon (miles de celdas de static batching ocultas por impostores) subió la vista inicial de 26 a 33 FPS sin cambiar la imagen. Probado en Linux (GL3+); falta recompilar para Windows y Android.

### CMake: FreeType del sistema en Linux (`CMake/Dependencies.cmake`)
- `Dependencies.cmake` compilaba su propia FreeType estática si no la había encontrado antes (el `find_package` está comentado), y lo hacía en cualquier configure desde cero. En Linux de escritorio, `libOgreOverlay` exportaba esos símbolos `FT_*` y Argon se caía al cargar la primera fuente (segfault al crear `Argon/DefaultTexture`), porque el proceso ya tenía cargada la `libfreetype.so.6` del sistema. Ahora busca la del sistema primero en Linux (no en Android, que no la tiene).

### RTSS: niebla del terreno (`OgreShaderGenerator.h`)
- Upstream (`49e3ce113`) hizo que `FFPFog` tome el modo de niebla del scheme del `ShaderGenerator` (`getFogMode`) en lugar del scene manager activo, y un scheme no registrado devolvía `FOG_NONE`. Los materiales del terreno se generan fuera de los schemes del RTSS, así que se compilaban sin niebla (en `Examples/TerrainExample` las montañas se veían oscuras, sin la bruma del horizonte). Ahora, sin scheme, `getFogMode` usa el modo del scene manager activo, como antes.

### CI: jobs con la configuración de Argon (`.github/workflows/ci-build.yml`)
- `android` compilaba los bindings de Java (OgreJNI) con NDK r25c y `custombuild`, Ogre en doble precisión con Wayland: nada de eso lo usa Argon, y fallaban desde antes del merge de 2026-12. Ahora `android` compila como `instrucciones-android.txt` (NDK r27d, C#, sin Bullet ni Vulkan) y `custombuild` pasa a ser `argon-linux`, como `RebuildOgre.sh` (Release, C#, Assimp, sin Bullet). Los dos compilan SWIG 4.0.0, la versión que fija Argon, con PCRE (`Ogre.i` usa `%rename` con regex), y lo guardan en caché. Al traer cambios de upstream, conservar estos dos jobs.

### Main/Assimp: tamaño máximo de texturas (`OgreImage.h/.cpp`, `OgreImageFilteredResampler.h/.cpp`, `stb_image_resize2.h`, `OgreMesh.h/.cpp`, `AssimpLoader.cpp`)
- `stb_image_resize2.h` v2.51 (commit `a4f303e34` de `nothings/stb_image_resize`, sin cambios), compilado con símbolos estáticos en `OgreImageFilteredResampler.cpp`. El repo `nothings/stb` ya no lo mantiene: su copia en `deprecated/` es vieja.
- `Image::Filter` suma `FILTER_BOX`, `FILTER_TRIANGLE`, `FILTER_MITCHELL` y `FILTER_CATMULL_ROM`, que `Image::scale` resuelve con stb. Los valores anteriores y su resultado no cambian. `Image::limitSize(maximumSize, filter)` achica una imagen 2D sin comprimir conservando la proporción.
- `Mesh::setLoaderOption(name, value)` escribe el `_AssimpLoaderOptions` que `AssimpLoader` ya leía, porque desde SWIG no se puede crear ese `Any`. No agrega miembros a `Mesh`.
- `AssimpLoader`: opciones `maximumTextureSize` (0 = enteras) y `textureFilter` (número de `Image::Filter`), para las texturas embebidas y las que el modelo nombra por archivo. Sin la opción, carga como antes. Si la textura existe con otro límite, reemplaza su contenido y conserva el recurso.
- API nueva en los bindings: hay que recompilar y regenerar SWIG. Test: `Image.LimitSize` en `Tests/OgreMain/src/General.cpp`. Compilado y probado en Windows (D3D11); Linux y Android sin compilar.

### D3D11: clave de la caché de microcódigo con los includes resueltos (`OgreD3D11HLSLProgram.cpp`)
- `prepareImpl` resuelve los `#include` antes de buscar en la caché. Antes los resolvía `compileMicrocode`, después de buscar y antes de guardar, así que un shader con includes se guardaba con una clave y se buscaba con otra: nunca se encontraba y se recompilaba en cada arranque. GL ya los resolvía antes.
- `getNameForMicrocodeCache` suma a la clave los defines, el punto de entrada y las opciones `column_major_matrices` y `enable_backwards_compatibility`: sin eso, cambiar un define en un `.program` usaba el bytecode viejo.
- Sin cambios de API: basta con recompilar `RenderSystem_Direct3D11` y copiar la DLL. Un `cache.bin` anterior sigue siendo válido, pero sus entradas no se usan. Probado en Argon (Walkers): arranque de 27 s a 7 s con la caché.

### Terrain: cantidad de luces del perfil (`OgreTerrainMaterialGeneratorA.h/.cpp`)
- `SM2Profile::setLightCount(int32)` y `getLightCount()` cambian la cantidad de luces del render state principal (antes fija en 1, la direccional) y regeneran el material si cambia. El valor inicial pasa de 1 a 8, como el `max_lights` de `Argon/Standard`, y el pase de alto detalle fija `setMaxSimultaneousLights` con ese valor para recibir 16 o 32. El composite map y la técnica de bajo detalle siguen con una luz. Lo usa Argon para `maxLights` de `Terrain:Load`, para que las luces puntuales y los spots iluminen el suelo.
- API nueva en los bindings: hay que recompilar y regenerar SWIG. Probado en Linux (GL3+); Android compilado, sin probar en el teléfono; Windows sin recompilar todavía.

### Terrain: capas triplanares (`OgreTerrain.h/.cpp`, `OgreTerrainRTShaderSRS.cpp`)
- `Terrain::LayerInstance` suma `triplanar` (falso por defecto), con `Terrain::isLayerTriplanar` y `setLayerTriplanar`, que regenera el material. No se guarda en el formato serializado del terreno.
- `TerrainSurface`: si alguna capa es triplanar (y la alineación es `ALIGN_X_Z`, y no es el composite map), pasa la posición en espacio de objeto del vertex al pixel shader, guarda la normal del terreno antes de llevarla a espacio de vista y, en esas capas, llama a `blendTerrainLayerTriplanar` con la altura, `1 / worldSize` y esa normal. Las demás capas siguen llamando a `blendTerrainLayer`, así que un `TerrainSurface.glsl` viejo sigue andando mientras ninguna capa sea triplanar. El shader vive en Argon (`OgreMedia/Terrain/TerrainSurface.glsl`).
- API nueva en los bindings: hay que recompilar y regenerar SWIG (tocar `OgreTerrain.i` para que se regenere). Probado en Linux (GL3+); Windows y Android sin recompilar.

### Herramientas locales (`51c7ecab9`)
- `CLAUDE.md` y scripts `build*.bat` (sin trackear salvo `CLAUDE.md`). Este `CustomChangelog.md`, referenciado desde `CLAUDE.md`.

### GLES2: PF_DEPTH32F como textura de profundidad
- `RenderSystems/GLES2/src/OgreGLES2PixelFormat.cpp`: en la tabla de formatos con tamaño, `PF_DEPTH32F` pasa de `GL_NONE` a `{GL_DEPTH_COMPONENT, GL_FLOAT, GL_DEPTH_COMPONENT32F}` (GLES 3). Con `GL_NONE`, la profundidad de los compositores de Argon (`Argon/WaterRefraction`, `Argon/SceneDepth`) caía a una textura de color que nunca se escribe, y la refracción del agua y las partículas después del AO leían 0 en Android.

### Main/GL3Plus/GLES2/D3D11: `HardwareTimerQuery` (tiempos de GPU)
- `OgreHardwareTimerQuery.h`: `begin()` y `end()` emiten un timestamp de GPU cada uno (los intervalos se pueden anidar), `isStillOutstanding()` no bloquea y `pullElapsedMilliseconds(double*)` devuelve `false` si el intervalo no es válido. `RenderSystem::createHardwareTimerQuery()` es virtual y devuelve `NULL` por defecto (los render systems que Argon no usa no cambian); `destroyHardwareTimerQuery()` y la lista `mHwTimerQueries`, liberada en `shutdown()`, siguen el patrón de las occlusion queries.
- GL3Plus: `glQueryCounter(GL_TIMESTAMP)`, con GL 3.3 o `GL_ARB_timer_query`.
- GLES2: `glQueryCounterEXT(GL_TIMESTAMP_EXT)` solo con `GL_EXT_disjoint_timer_query`; descarta el intervalo si `GL_GPU_DISJOINT_EXT` está activo y recrea las queries al perder el contexto.
- D3D11: dos `D3D11_QUERY_TIMESTAMP` por query y un `D3D11_QUERY_TIMESTAMP_DISJOINT` por frame (`D3D11TimerDisjoint`), que abre la primera query que empieza en el frame (`D3D11RenderSystem::_getTimerDisjoint`) y cierra `D3D11RenderWindowSwapChainBased::swapBuffers` antes del `Present` (`_closeTimerDisjoint`). Sin timer queries no se abre nada.
- `Ogre.i`: `%include "OgreHardwareTimerQuery.h"` con `%apply double* OUTPUT { double* result }` y `%clear` justo después, para no cambiar `ScriptTranslator::getDouble`.
