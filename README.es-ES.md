

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="pictures/FocusPath-dark.svg" />
    <img src="pictures/FocusPath.svg" alt="FocusPath logo" width="400" />
  </picture>
</p>

# FocusPath

FocusPath es una utilidad de escritorio diseñada para ayudarte a rastrear tu productividad al comparar el uso planificado de aplicaciones con tu concentración real. Monitorea las transiciones de ventanas activas en X11, identifica rachas de distracción y genera informes visuales detallados basados en SVG.

🎥 **Para conocer más sobre FocusPath:** [Mira nuestro video aquí.](https://youtu.be/2Ad7iqPG2-s)

---

### Funcionalidades Principales
- **Planificación de Flujos de Trabajo:** Agrega aplicaciones específicas a una lista blanca para una sesión, establece la duración objetivo y asígnale un emoji.
- **Rastreo X11 en Tiempo Real:** Monitorea los cambios de enfoque y los títulos de las ventanas cada 200 ms para construir un registro de actividad preciso.
- **Análisis de Datos:** Procesa registros JSONL crudos para calcular el tiempo dedicado a tareas productivas frente a las improductivas.
- **Informes Visuales:** Genera automáticamente gráficos SVG (Línea de tiempo, Gráfico circular, Tabla de uso) para cada sesión.
- **Historial y Plantillas:** Guarda tus configuraciones favoritas como plantillas y revisa las tendencias de productividad anteriores.

### Requisitos Previos
- **SO:** Linux con X11 (Wayland no es compatible actualmente para el rastreo de ventanas).
- **Marco de Trabajo:** Qt 5.15+ o Qt 6 (módulos Widgets y SVG).
- **Herramientas de Compilación:** CMake 3.16+ y un compilador compatible con C++17.
- **Dependencias:** Encabezados de desarrollo de X11 y `nlohmann-json`.

### Compilación e Instalación
```bash
git clone https://github.com/alihaydarsucu/FocusPath
cd FocusPath
cmake -S . -B build
cmake --build build
./build/focuspath
```
*Nota: Si Qt está instalado en una ruta no estándar, usa `-DCMAKE_PREFIX_PATH` durante el paso de configuración.*

### Cómo Usarlo
1. **Inicialización:** Ejecuta la aplicación. Creará automáticamente los directorios `logs/` y `workflows/`.
2. **Configuración:** Abre la página **Configuración de Flujo de Trabajo**, busca las aplicaciones que deseas usar y finaliza los parámetros de tu sesión (nombre, emoji, tiempo).
3. **Enfoque:** Haz clic en **Iniciar Rastreo**. La aplicación se minimizará/pasará a segundo plano y comenzará a registrar tu actividad en X11.
4. **Revisión:** Una vez que finalice el temporizador, la página **Resultados** mostrará tus gráficos de rendimiento.

### Datos y Arquitectura
- **Registros (Logs):** Se guardan como archivos `.jsonl` en `logs/`. Cada entrada incluye el ID de la ventana, clase, título y duración.
- **Gráficos:** Los archivos SVG se almacenan en `results/` para su revisión posterior.
- **Motor:**
    - `SystemController` & `SystemHandler`: Orquesta el bucle de tics de 200 ms.
    - `WindowTracker`: Interfaz directa con X11 para la captura de enfoque.
    - `EfficiencyMeter`: Orquestador de alto nivel para el flujo de análisis.
    - `LogParser` & `AttentionAnalyzer`: Lógica central para convertir registros crudos en métricas.

### Solución de Problemas
- **Gráficos Faltantes:** Asegúrate de que el intervalo de tiempo de tu flujo de trabajo coincida con los archivos de registro generados.
- **Sin Datos en los Registros:** Verifica que estés ejecutando una sesión X11. Los entornos Wayland no permiten el rastreo estándar de enfoque X11.
- **Errores de Compilación:** Asegúrate de que todos los módulos SVG de Qt estén instalados (por ejemplo, `libqt5svg5-dev` o `qt6-svg-dev`).

### Licencia
Distribuido bajo los términos que se encuentran en el archivo [LICENSE](LICENSE).
