# AC Hockey Scores

Plugin nativo para OBS Studio que muestra **un partido de hockey sobre hielo en vivo**: el marcador con los escudos, la pista con cada tiro y cada gol, el relato en español, las estadísticas, el marcador por periodos, los líderes del partido y la tabla de posiciones. Pensado para directos de reacción: tu audiencia sigue el partido con datos, sin transmitir la imagen.

[English](README.en.md)

## Funciones

- **Liga → Partido**: NHL, NCAA (masculino y femenino), Juegos Olímpicos y Copa del Mundo de Hockey, más «🔴 En vivo ahora (todas las ligas)».
- **Partido fijo o automático**: elige un partido, o «Automático» para mostrar el que está en vivo. Los que están en el intermedio siguen en la lista.
- **9 fuentes**, cada una por separado en «Fuentes → +»:
  - **Hockey · Marcador**: 6 diseños (Clásico, Estadio, Choque, Tarjeta, Flotante y Limpio), con periodo y reloj: «2P 12:31», «INTERMEDIO», «PR», «SO».
  - **Hockey · Pista en vivo**: cada tiro donde se lanzó (goles, tiros atajados, desviados y bloqueados), el último con su etiqueta y el disco deslizándose a la portería. Vista desde arriba o en perspectiva de estadio. Cada equipo ataca siempre el mismo lado aunque cambien de campo entre periodos.
  - **Hockey · Relato en vivo**: cada jugada en español («¡GOL de Jack Eichel! (10.º de la temporada, tiro de muñeca). Asistencias: Mitch Marner y Victor Olofsson.»).
  - **Hockey · Estadísticas del partido**: tiros a puerta, saques ganados, cargas, tiros bloqueados, power play, recuperaciones, pérdidas y minutos de penalización.
  - **Hockey · Marcador por periodos**: goles de cada periodo, prórroga y shootout, con el récord de cada equipo.
  - **Hockey · Evolución del marcador**: la diferencia de goles a lo largo del partido (la NHL no publica probabilidad de victoria).
  - **Hockey · Líderes del partido**: goles, asistencias y puntos de cada equipo, con foto.
  - **Hockey · Tabla de posiciones**: la conferencia del partido (PJ, G, P, PR y puntos), con sus dos equipos resaltados.
  - **Hockey · Resultados de la jornada**: los partidos del día en la liga.
- **Fuentes conectadas**: con la casilla «Conectar con las demás fuentes de hockey», al cambiar el partido en una fuente cambian todas.
- **Dock de repeticiones** (**Ver → Paneles → Hockey · Repeticiones**): atrasa o adelanta por las jugadas del partido y la Pista en vivo las repite con el disco en movimiento, mientras el Relato en vivo y la Evolución del marcador vuelven a ese momento con su marcador de entonces. Botones primera, anterior, repetir, siguiente y «VIVO»; línea del partido con los periodos, goles y penalizaciones (clic para ir a un momento); filtros Todas, Goles, Tiros y Penalizaciones; velocidad del disco; repetición automática de cada gol (vuelve al vivo a los 12 s); marca «REPETICIÓN · 2P 12:31» opcional; atajos de teclado en **Ajustes → Atajos**; y el botón para apoyar en Ko-fi.
- **Se actualiza solo**: al abrir OBS revisa si hay versión nueva, muestra sus novedades y la instala al reiniciar.

## Instalación

Descarga el archivo de tu sistema desde [Releases](https://github.com/alejox/alejox-obs-hockey-scores/releases) y sigue `INSTALL.txt`:

- **Windows**: cierra OBS y extrae la carpeta `obs-hockey-scores` en `C:\ProgramData\obs-studio\plugins\`.
- **macOS** (Apple Silicon, macOS 13+): cierra OBS y copia `obs-hockey-scores.plugin` en `~/Library/Application Support/obs-studio/plugins/`. No está notarizado: si macOS lo bloquea, ejecuta `xattr -dr com.apple.quarantine ~/Library/Application\ Support/obs-studio/plugins/obs-hockey-scores.plugin`.
- **Linux**: `tar -xzf obs-hockey-scores-*-linux-x86_64.tar.gz -C ~/.config/obs-studio/plugins`

Luego en OBS: **Fuentes → + → Hockey · …**.

## Datos

Marcadores, jugadas, escudos y fotos vienen de la API pública de ESPN. No necesita clave ni cuenta. Es una API no oficial: si cambia, el plugin puede dejar de leer partidos hasta una actualización. La pista muestra dónde se lanzó cada tiro registrado; el deslizamiento del disco es una animación. Las ligas universitarias y olímpicas traen marcador y resultados, pero ESPN no publica sus jugadas: la pista y el relato solo se llenan en la NHL.

## Compilar

```bash
cmake --preset linux-x86_64        # o windows-x64 / macos
cmake --build --preset linux-x86_64
```

Tests del núcleo (sin OBS ni Qt):

```bash
cmake -S tests -B build_tests
cmake --build build_tests
ctest --test-dir build_tests --output-on-failure
```

## Publicar una versión

1. Agrega la sección `## <versión>` a `CHANGELOG.md` (con `### Español` y `### English`).
2. Sube la versión en `buildspec.json` y súbelo a `main`. El workflow **Release** compila Windows, macOS y Linux y publica la Release `v<versión>`.

¿Te sirve? [Invítame un café en Ko-fi](https://ko-fi.com/alejoxcode).

Licencia GPL-2.0, como OBS Studio.
