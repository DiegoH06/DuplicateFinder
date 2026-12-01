# DuplicateFinder

DuplicateFinder es una herramienta CLI de solo lectura para localizar archivos duplicados en Windows 10/11. Compara primero el tamaño y calcula SHA-256 únicamente entre archivos de igual tamaño. Lee cada archivo en bloques de 1 MiB, sin cargarlo completo en memoria.

## Funcionalidades

- Recorrido recursivo de directorios por defecto, con opción de limitarlo al nivel indicado.
- Identificación de archivos regulares y agrupación por tamaño y SHA-256.
- Informe legible o JSON con conteos, tamaños, rutas y espacio potencialmente recuperable.
- Errores individuales reportados sin cancelar el análisis completo.
- Omite enlaces simbólicos y puntos de reanálisis (incluidas junctions en Windows).
- Detecta cambios de tamaño o fecha de modificación mientras se calcula un hash y omite ese resultado.
- No elimina, modifica ni mueve archivos.

## Capturas de pantalla

### Inicialización, versión y ayuda
![DuplicateFinder - Version and Help](images/Help-version.png)

### Detección de archivos duplicados
![DuplicateFinder - Scan](images/Scan.png)

### Resultados en formato JSON
![DuplicateFinder - JSON Output](images/Scan-json.png)

## Tecnologías y requisitos

- C++20 y GCC MinGW-w64 (probado con TDM-GCC 10.3.0).
- `mingw32-make` para compilar y PowerShell 5.1 o posterior para ejecutar las pruebas.
- No requiere bibliotecas externas ni CMake.

## Compilación

Desde PowerShell o una terminal de VS Code con GCC y `mingw32-make` en `PATH`:

```powershell
mingw32-make
```

El Makefile genera `DuplicateFinder.exe` con optimización Release (`-O2 -DNDEBUG`). Para limpiar los productos de compilación:

```powershell
mingw32-make clean
```

## Uso

```powershell
.\DuplicateFinder.exe scan "D:\Documentos"
.\DuplicateFinder.exe scan "D:\Documentos" --recursive
.\DuplicateFinder.exe scan "D:\Documentos" --json
.\DuplicateFinder.exe scan "D:\Documentos" --no-recursive
.\DuplicateFinder.exe version
.\DuplicateFinder.exe help
```

La recursión está activada por defecto; `--recursive` se acepta de forma explícita. Se puede combinar con `--json`. El comando `scan` informa los archivos no procesados y devuelve código de salida 1 si hubo errores de acceso o lectura, 0 si terminó sin errores y 2 ante argumentos incorrectos.

El espacio recuperable estima que se conservaría una copia de cada grupo: `(cantidad - 1) × tamaño`. No presupone que el usuario vaya a borrar archivos.

## Pruebas

```powershell
mingw32-make test
```

Las pruebas crean sus fixtures exclusivamente en directorios temporales. Cubren el vector conocido de SHA-256, nombres diferentes con contenido idéntico, nombres iguales con contenido distinto, tamaños distintos, directorios vacíos y anidados, rutas con espacios, archivos grandes y una modificación concurrente. La prueba de permisos se omite si el entorno no aplica la ACL denegada al usuario actual.

## Limitaciones conocidas

- SHA-256 es una huella criptográfica; la igualdad se determina por tamaño y hash y, como todo sistema basado en hashes, existe una probabilidad teórica de colisión.
- El control de cambios compara tamaño y fecha de modificación antes y después de la lectura. Cambios concurrentes que restauren ambos metadatos podrían no detectarse.
- El acceso a archivos bloqueados por otra aplicación depende de los permisos y las reglas de compartición de Windows.
- Los directorios ilegibles pueden no producir el mismo detalle de error en todas las versiones de Windows; los errores que reporta el iterador se incluyen en el informe.
