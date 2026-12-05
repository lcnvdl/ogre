# CustomChangelog

Cambios propios de este fork (`origin` = `lcnvdl/ogre`) respecto de Ogre oficial (`upstream` = `OGRECave/ogre`). Sirve para revisar qué hay que conservar o adaptar al traer cambios de `upstream`.

- Base de `upstream`: `10d76cd8c` (2026-10-21, "Terrain: count actual PSSM splits in layer limit"), traída con el merge `dffa23f3f` (2026-10-22, sin conflictos; trae la capa de acceso a archivos UTF-8 y arreglos de esqueletos en Assimp). Bases anteriores: `68782dcd4` (merge `031959d42`) y `0420e6ba5`.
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

### Overlay: alto de celda de las fuentes con stb (`OgreFont.cpp`)
- En la rama sin FreeType, `_prepareFont` calculaba la celda como `alto del glifo más alto * 1.125`, pero `_loadGlyphs` escribe cada glifo desde `mTtfMaxBearingY + r.top`. Las colas (`g`, `j`, `y`, `@`) se pasaban de la celda: salían recortadas y se pintaban en el separador y en la fila siguiente del atlas, lo que se veía como trazos sueltos encima de otras letras.
- Ahora la celda mide como mínimo `mTtfMaxBearingY + max_descent`. A igual alto de carácter, las fuentes cuya celda crece se ven hasta un 10 % más chicas (Roboto Slab Bold a 64 pt pasa de 97 a 101 texels; Exo2 a 32 pt, de 47 a 52).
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

### Media: niebla con inicio y opacidad máxima (`Media/RTShaderLib/FFPLib_Fog.glsl`)
- En los modos exponenciales, `FFP_FogFactor` cuenta la distancia desde `fogParams.y` (el inicio lineal, que Ogre ignoraba en esos modos), así lo cercano queda sin niebla.
- `FFP_PixelFog` limita la cantidad de niebla con el alfa del color de niebla (Argon guarda ahí la opacidad máxima) y mezcla solo el RGB: conserva el alfa del color base en vez de llevarlo al alfa de la niebla.
- Es la misma copia que `OgreMedia/RTShaderLib` de Argon (`UpdateBinaries.bat` la copia del fork) y la misma curva que `ArgonFog.glsl` de Argon. No hay que recompilar nada. Probado en Windows con D3D11 (2026-11-26); Linux y Android sin probar.

### Terrain: cortes de sombra del SceneManager (`OgreTerrainMaterialGeneratorA.cpp`)
- Sin `SM2Profile::setReceiveDynamicShadowsPSSM`, el SRS de sombras del terreno se creaba sin `split_points`: un solo mapa con rango 0, y el terreno nunca recibía sombras. Ahora la función `static` `getShadowSplitPoints` usa, en este orden, el PSSM del profile, el `PSSMShadowCameraSetup` del SceneManager (`getShadowCameraSetup`) o un solo mapa de 0 a `getShadowFarDistance()`. La usan `getMaxLayers` y `generate` (LOD alto y bajo), así que la cuenta de unidades de textura coincide con los mapas que se crean.
- Los cortes se copian al generar el material: hay que configurar las sombras antes de cargar el terreno. Sin cambios en headers ni en la API.

### Media: lector de sombras con el formato de Argon (`Media/RTShaderLib/SGXLib_IntegratedPSSM.glsl`)
- En la rama sin `PSSM_SAMPLE_CMP` ni array texture, `SGX_ShadowPCF4` lee los mapas que escribe `Argon/ShadowCaster`: compara la `z/w` del receptor, sin remapear, contra el canal G, con un bias mínimo y un PCF bilineal de 2×2. Argon solo lo usa para el terreno. Es la misma copia que `OgreMedia/RTShaderLib` de Argon: `UpdateBinaries.bat` la copia del fork, así que el cambio tiene que estar acá.

### Main: recorte de casters por cascada PSSM (`OgreShadowCameraSetupPSSM.h/.cpp`, `OgreTextureShadowRenderer.cpp`)
- La cámara de culling de cada mapa de sombra se armaba siempre con `mCullCameraSetup` (`DefaultShadowCameraSetup`): un cuadrado ortográfico de `2 × shadowFarDistance` alrededor de la cámara, igual para todas las cascadas. Cada cascada recorría y dibujaba todos los casters del área, aunque su tramo fuera mucho más chico.
- `PSSMShadowCameraSetup::getCullingCamera` (público, no virtual: no cambia la vtable ni el layout, no hace falta regenerar SWIG) arma, para luces direccionales, una cámara ortográfica con vista custom que cubre en el plano de la luz las 8 esquinas del tramo de la cascada (con el mismo padding que `getShadowCamera` y un 2 % de margen para el PCF) y se extiende hacia la luz hasta `getShadowDirectionalLightExtrusionDistance`, para conservar los casters de afuera que proyectan adentro. Las demás luces siguen con `DefaultShadowCameraSetup`.
- `TextureShadowRenderer::updateShadowTextures` la usa cuando el setup de la luz (el propio o `mDefaultShadowCameraSetup`) es un `PSSMShadowCameraSetup`; si no, sigue igual. Como `FocusedShadowCameraSetup` se ajusta al AABB de los casters encontrados, las cascadas cercanas quedan además más ajustadas.
- Medido en Argon (pueblo de Walkers, sol con 3 cascadas, `farDistance = 90`): antes 1454/1454/1454 batches por cascada (4362 por frame, 1,14 M de triángulos); después 168/336/909 (1413, 658 k triángulos). Sin diferencias visibles en las sombras. Probado en Windows con D3D11 (2026-11-21); Linux y Android sin recompilar todavía.

### Main: máscaras por cascada y caché de las cascadas lejanas (`OgreSceneManager.h/.cpp`, `OgreShadowCameraSetupPSSM.h/.cpp`, `OgreTextureShadowRenderer.cpp`)
- `SceneManager::setShadowCascadeVisibilityMask(cascadeIndex, mask)` / `getShadowCascadeVisibilityMask`: una máscara extra por cascada de las luces direccionales (hasta 8, `0xFFFFFFFF` por defecto). El viewport del mapa `j` usa `lightMask & vpMask & cascadeMask[j]`, así cada caster elige en qué cascadas se dibuja con sus visibility flags. Las demás luces la ignoran.
- `PSSMShadowCameraSetup::setCachedSplits(cachedSplitCount, refreshDistance)`: las últimas `cachedSplitCount` cascadas (al menos una queda sin caché) no se ajustan al tramo del frustum sino a un cuadrado ortográfico centrado en la posición de la cámara, de lado `2 × (fin del tramo + refreshDistance)` y alineado a texels; la cámara de culling usa la misma caja. Así el mapa sigue cubriendo el tramo aunque la cámara gire o avance hasta `refreshDistance`.
- `TextureShadowRenderer::updateShadowTextures` no vuelve a dibujar un mapa cacheado (ni prepara su cámara) mientras la luz, la cámara que lo pide y la dirección de la luz (umbral de unos 0,1°) sean las mismas y la cámara no se haya movido más de `refreshDistance`. La cámara de textura queda congelada y los receptores siguen usando su matriz. `SceneManager::invalidateShadowCascadeCache()` lo fuerza; cambiar una máscara o recrear las texturas también. No se cachea con texturas de varias capas (`TU_TARGET_ALL_LAYERS`).
- Cambia la API pública y el layout de `SceneManager` y `PSSMShadowCameraSetup`: hay que recompilar todo y regenerar SWIG. Lo usa Argon para `Mesh.castShadowMode` y `Mesh.shadowDistance`.

### Main: el foco de las luces direccionales cubre todos los receptores visibles (`OgreShadowCameraSetupFocused.cpp`)
- `FocusedShadowCameraSetup::calculateB` (lo usan Focused, LiSPSM y PSSM) recortaba, para luces direccionales, el frustum con `receiverBB ∩ sceneBB`, y `sceneBB` es el AABB de los casters que dibujó la cámara del mapa en el frame anterior. Un receptor visible fuera de esa caja (un piso con `castShadows = false`) quedaba fuera del rango de profundidad del mapa, por detrás de 1, y en los texels sin casters se comparaba contra el blanco con que se limpia el mapa: una franja de sombra que seguía a la cámara y dependía de qué casters entraban en cada cascada. Ahora recorta solo con `receiverBB`. Los casters más cerca de la luz que el cuerpo B se conservan con el depth clamp o con la extrusión hacia la luz.
- Sin cambios de API ni de layout. Probado en Windows con D3D11 (Argon, `Examples/ShadowSpike` con N y F, 2026-12-02); Linux y Android sin recompilar todavía.

### Bindings: `ShadowCameraSetup::asPSSM()` (`Ogre.i`)
- `PSSMShadowCameraSetup::create()` devuelve un `ShadowCameraSetupPtr`, y en C# no había forma de llegar a `calculateSplitPoints`, `setOptimalAdjustFactor` o `setSplitPadding` (el constructor del wrapper es `internal`). Un `%extend` agrega `asPSSM()`, un `dynamic_cast` que devuelve un wrapper sin dueño (el `ShadowCameraSetupPtr` mantiene vivo el objeto) o `null`.
- Solo cambia el wrapper SWIG. Lo usa Argon para las sombras en cascada de las luces direccionales. Linux y Android sin recompilar todavía.

### Media: `texture2DLod` en GLSL 1.10 con Mesa (`Media/Main/GLSL_GL3Support.glsl`)
- Los shaders sin `#version` se compilan como GLSL 1.10, donde `texture2DLod`/`textureCubeLod` no existen en un fragment shader. El driver de NVIDIA los acepta igual, pero Mesa (Intel, AMD, `llvmpipe`) no compila el shader. Para los fragment shaders de GL de escritorio con `__VERSION__ < 130` se habilita `GL_ARB_shader_texture_lod`, que las agrega. GLES y Vulkan no cambian.
- Probado en Linux con `llvmpipe` (Docker con Xvfb) y con NVIDIA (2026-11-27). Lo usa Argon en su material estándar, la UI y los post-efectos.

### Terrain: affector de colisiones de partículas (`OgreParticleCollisionAffector.h/.cpp`, `OgreTerrain.cpp`, `OgreTerrain.i`)
- Affector nuevo `Collision` (`ParticleCollisionAffector`): las partículas chocan con un plano (en el espacio del nodo padre; en espacio World se transforma cada frame, así que sigue al nodo) y con los `Terrain` cargados (solo `ALIGN_X_Z`), con `bounce`, `dampen`, `lifetime_loss`, `min_kill_speed` y `radius`, como el módulo Collision de Unity. A diferencia de `DeflectorPlane`, mira dónde queda la partícula después del movimiento del frame y empuja afuera las que ya están del otro lado, así que una partícula apoyada no atraviesa la superficie.
- Va en el componente Terrain porque lee `Ogre::Terrain`: cada `Terrain` se registra en el constructor y se quita en el destructor. La fábrica es estática (no la borra nadie) y se registra con `ParticleCollisionAffector::registerFactory()`, expuesto en `OgreTerrain.i`.
- API nueva en el componente Terrain y en los bindings: hay que recompilar y regenerar SWIG. Lo usa Argon para `collision` en `ParticleEffect.Define`. Probado en Linux (GL3+); Android compilado; Windows sin recompilar todavía.

### Componente PagedGeometry (OGRECave/ogre-pagedgeometry, `c58f8ba`)
- Traído con `git subtree add --squash` a `Components/PagedGeometry/upstream/` (zlib). Se actualiza con `git subtree pull --prefix Components/PagedGeometry/upstream https://github.com/OGRECave/ogre-pagedgeometry.git master --squash`; los cambios nuestros dentro de `upstream/` se listan acá.
- `Components/PagedGeometry/CMakeLists.txt` propio, con la opción `OGRE_BUILD_COMPONENT_PAGEDGEOMETRY` (depende de Terrain). No usa el `CMakeLists.txt` de ellos porque agrega flags de x86 fuera de MSVC que rompen arm64. La biblioteca no tiene macros de exportación: siempre es estática con `POSITION_INDEPENDENT_CODE` y queda dentro de `libOgre` (la de los bindings).
- `Forests::PagedGeometryFacade` (`include/OgrePagedGeometryFacade.h`, `src/`): lo que SWIG no puede envolver. `addBatchLevel`, `addWindBatchLevel`, `addImpostorLevel` y `addGrassLevel` en lugar del template `addDetailLevel<T>`, y `setTerrainHeightFunction`/`clearHeightFunction` para `GrassLoader` y `TreeLoader2D`, que toman un puntero a función: la altura sale de `TerrainGroup::getHeightAtWorldPosition` más la `y` del origen del grupo (OgreTerrain devuelve la altura relativa a su origen y PagedGeometry espera la de mundo).
- Bindings: `include/OgrePagedGeometry.i` (módulo `OgrePagedGeometry`), con `PagedGeometry`, `GrassLoader`/`GrassLayer`, `TreeLoader2D`/`3D`, los ajustes estáticos de `ImpostorPage` y la fachada.
- Los shaders (`bin/media/shaders`) se instalan en `Media/PagedGeometry`.
- Cambios en `upstream/`:
  - Niebla exponencial: `Default_fp.glsl` solo calculaba la niebla lineal, así que con `FOG_EXP`/`FOG_EXP2` (`fogParams.z` y `w` en 0) todo lo que dibujaba PagedGeometry salía del color de la niebla. Ahora `FOG_TYPE` (1 exponencial, 2 exponencial al cuadrado, otro lineal) elige la fórmula, igual que `FFPLib_Fog.glsl` del fork (las exponenciales empiezan en `fogParams.y` y el alfa del color de niebla limita la cantidad). `PagedGeometry.program` suma `Default_AlphaTest_FogExp`/`FogExp2` y `Default_FogExp`/`FogExp2`, y `PagedGeometry::getFragmentProgramName` y el nuevo `static getAlphaTestFragmentProgramName(FogMode)` (también lo usa `StaticBillboardSet`, que ahora incluye `PagedGeometry.h`) eligen el programa según el modo de niebla del SceneManager.
  - Color de los materiales sin textura en `BatchPage` y `WindBatchPage`: `BatchPage_vp.glsl` ignoraba el color del material y `Default_fp.glsl` siempre muestrea `texMap`, así que un modelo con colores y sin texturas (los de Kenney, por ejemplo) se dibujaba negro de cerca y con color en los impostores. Ahora `BatchPage::_setupMaterialColour` liga `matDiffuse` al color difuso del pass (`ACT_SURFACE_DIFFUSE_COLOUR`, que el vertex shader multiplica) y, si el pass no tiene unidades de textura, le agrega una textura blanca de 1×1 (`PagedGeometry/White`, grupo interno).
  - `ImpostorPage` creaba sus nodos compartidos (`ImpostorPage::renderNode` y `cameraNode`) como hijos del nodo de la primera `PagedGeometry` y los destruía con el nodo de la última: con varias `PagedGeometry` con impostores (una por especie en Argon), destruir la primera dejaba los nodos huérfanos y `removeAndDestroyChild` fallaba al final. Ahora cuelgan de la raíz del `SceneManager` y se destruyen con `destroySceneNode`.

### Componente Water (OGRECave/ogrewater, `6630c4a`)
- Traído con `git subtree add --squash` a `Components/Water/upstream/` (MIT). Se actualiza con `git subtree pull --prefix Components/Water/upstream https://github.com/OGRECave/ogrewater.git master --squash`.
- `Components/Water/CMakeLists.txt` propio, con la opción `OGRE_BUILD_COMPONENT_WATER`: compila solo `upstream/OgreWater/*.cpp`, sin la app de ejemplo. Estática con `POSITION_INDEPENDENT_CODE` dentro de `libOgre`, por el mismo motivo que PagedGeometry. Bindings: `include/OgreWater.i` (módulo `OgreWater`, clase `OgreWater::Water`).
- Los recursos se instalan en `Media/OgreWater`, sin `Sky.material` (es de la app de ejemplo) y con las dos texturas que usan los materiales, `WaterNormal1.tga` y `flare_alpha.dds`, de `Samples/Media`.
- Cambios en `upstream/OgreWater/OWWater.cpp`/`.h`:
  - `~Water` llamaba a `mWindow->removeAllListeners()`, que también quitaba las cadenas de compositores de la ventana (`CompositorChain` es listener de su render target), y no destruía nada de lo que creaba. Ahora quita solo su listener y destruye las partículas, el listener de la render queue, el compositor `OgreWater/PostProcessingFog`, el plano, los materiales de cáusticas, las 5 render textures (descargándolas primero, porque los materiales las siguen referenciando) y las 5 cámaras. Con eso se puede destruir y volver a crear (cambio de cámara o de tamaño de la ventana): los nombres son fijos, así que hay una sola `Water` a la vez.
  - Punteros inicializados en el constructor (plano, texturas, cámaras, compositor) y `mCompositorViewport` nuevo, para quitar el compositor del viewport donde se agregó.
  - `createTextures` vuelve a resolver por nombre las texturas de `OgreWater/Water/Above`, `Below` y `OgreWater/PostProcessingFog`: los materiales se quedan con la textura que resolvieron la primera vez.
  - `postRenderTargetUpdate` (estaba comentado): al terminar cada render target del agua, vuelve al estado del render principal (plano visible, sin técnica de profundidad ni cáusticas de las texturas). El estado se fijaba solo en `preRenderTargetUpdate`, también el de la ventana, pero una cadena de compositores de la cámara dibuja la escena en su propio `preRenderTargetUpdate` de la ventana, que puede correr antes: la escena salía con la técnica de profundidad (todo rojo).
  - `update` copia el color de fondo del viewport de la cámara, con alfa 0, a los viewports de reflejo y refracción: sin skybox, el cielo es ese color y el reflejo salía negro. El alfa 0 es la marca del shader para "nada dibujado acá".
  - Las 5 cámaras del agua tienen las sombras apagadas en sus viewports (`setShadowsEnabled(false)`): con las sombras encendidas, cada una volvía a renderizar todas las cascadas, también la cacheada, para su propio frustum. En el pueblo de Walkers eran 18 pasadas de shadow map por frame en lugar de 2, de 17 a 31 FPS.
  - Con la cámara sobre el agua, `SceneDepthTexture` no se actualiza (solo la usa la niebla bajo el agua) y las otras 4 texturas solo mientras se ve algún fragmento del agua. Lo mide una `HardwareOcclusionQuery`: el plano es opaco y se dibuja antes que lo que lo tapa, así que al terminar su grupo de la render queue (`RenderQueueListener::renderQueueEnded`), si la cámara principal lo dibujó (`RenderObjectListener`), se vuelve a dibujar con `_injectRenderWithPass` y el pass de `OgreWater/VisibilityQuery` (clon de `OgreWater/Depth` sin escribir color ni profundidad). El resultado se lee en `update`, uno o dos frames después: al aparecer el agua, esos frames muestran lo que las texturas tenían cuando dejó de verse.
  - Cáusticas sobre la superficie: el material clonado se llamaba con el nombre de la técnica (`getName() + "Caustics"`), casi siempre vacío, así que el segundo material fallaba por nombre repetido. Ahora usa el nombre del material, como el caso bajo el agua.
- `OWWater.material` y `OWPPFog.material`: las render textures se declaran con `2d 0 PF_...` (los mismos mipmaps y formato con que las crea `Water`); antes Ogre avisaba «overriding previous declarations of texture». Los avisos «Parameter called ... does not exist» de los `param_named <sampler> int N` quedan: con GLSL 4.2 o más, `SAMPLER2D` fija el binding (igual al orden de los `texture_unit`) y Ogre no expone el sampler, pero en GLSL viejo y GLES esos `param_named` asignan las unidades.
- `OWAnimatedMesh` no se usa en ogrewater (la superficie es un plano fijo, `PT_PLANE` escalado) y `setWaterEntity` está declarada pero no implementada: SWIG la ignora.

### Herramientas locales (`51c7ecab9`)
- `CLAUDE.md` y scripts `build*.bat` (sin trackear salvo `CLAUDE.md`). Este `CustomChangelog.md`, referenciado desde `CLAUDE.md`.
