# colocacion-y-planificacion-de-procesos
Este proyecto tiene como objetivo el simular la técnica del First fit y el Worst fit como técnicas de colocación de  memoria y la planificación de procesos basado en round-robin
Para su compilación 

## Características

## Requisitos

- **Windows 10 o posterior** (usa `windows.h`, `conio.h` y colores ANSI).
- Consola de al menos **100 columnas × 27 filas** (maximiza la ventana).
- Compilador de C++17: **MinGW-w64 (g++)** o **Visual Studio (MSVC)**.

## Compilación

Sustituye `main.cpp` por el nombre de tu archivo.

**MinGW-w64 (g++):**
```bash
g++ -std=c++17 -O2 -static Proyecto Sistemas Operativos.cpp -o simulador.exe
```

**Visual Studio** (desde *Developer Command Prompt*):
```bat
cl /EHsc /std:c++17 /O2 /MT main.cpp /Fe:simulador.exe
```

## Ejecución

Ejecuta `simulador.exe` desde **cmd, PowerShell o Windows Terminal**
(algunas consolas integradas de IDE no muestran bien los colores).
Se piden estos parámetros, confirmando cada uno con **ENTER**:

| Parámetro | Valores |
|---|---|
| Memoria | 1 (1 MB), 2 (4 MB), 3 (8 MB) |
| Algoritmo | 1 (First Fit), 2 (Worst Fit) |
| Cuanto del sistema | 2 a 100 |
| Tamaño máximo por proceso | 1 KB hasta el tamaño de la memoria |
| Cuanto máximo por proceso | 1 a 100 |

Al terminar, **ENTER** inicia la simulación.

## Controles de teclado

| Tecla | Acción |
|---|---|
| `ENTER` | Iniciar la simulación / iniciar una nueva al terminar |
| `+` | Más rápido (−100 ms por ciclo, mínimo 100 ms) |
| `-` | Más lento (+100 ms por ciclo, máximo 2000 ms) |
| `A` | Página anterior de la memoria |
| `D` | Página siguiente de la memoria |
| `S` | Detener la simulación y ver estadísticas |
| `Q` | Salir (en la pantalla final) |

La velocidad inicial es de **500 ms** por ciclo.

## Cómo leer la pantalla

- **Memoria:** cada bloque muestra `ID`, tamaño en KB y el **cuanto restante**. Los huecos aparecen como `LIBRE`.
- Colores (según los turnos que le faltan al proceso):
  - verde: 1 turno o menos
  - amarillo: 2 turnos
  - rojo: 3 turnos o más
- Cola Round Robin:** `P<id>:<cuanto restante>`; el primero es el que se atiende. Si no caben todos, aparece `+N`.
- ENTRANTE:** el siguiente proceso por cargar y su estado.
- ATENDIENDO:** proceso en ejecución, con su cuanto antes → después, y `TERMINADO` si acabó.

## Estadísticas finales

Ciclos ejecutados, procesos generados, procesos atendidos (terminados),
procesos en cola al detener, proceso sin cargar, uso de memoria al detener y la
memoria final con el formato `[id,KB,cuanto]`.


