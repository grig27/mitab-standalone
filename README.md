# MITAB Standalone — эксперимент (GDAL 3.13.3)

## Цель

Собрать отдельную динамическую библиотеку MITAB непосредственно из выбранных,
неизменённых исходников GDAL. Никаких add_subdirectory(gdal), gdal.dll, gdal.lib,
libgdal.so, GDAL CMake target или собственной копии CPL/OGR. Сохранён C API
из grig27/mitab (93 функции); это прототип, не готовая замена рабочей DLL.

- upstream GDAL: v3.13.3, c8b4c45fca87d3e6fbf80e7a7898b8a661ad0edc
- legacy C API: grig27/mitab, 494c5df546bd777f71e6396426ac5af6ae7801b5
- оригинальные файлы GDAL не менялись; submodule фиксирует commit.

## Получение исходников

В архиве поставляется Git bundle родительского репозитория, а не копия GDAL.
Из каталога, куда распакован архив:

```sh
git clone mitab-standalone.bundle mitab-standalone
cd mitab-standalone
git submodule update --init --recursive
git submodule status
```

Git bundle содержит настоящий gitlink и .gitmodules. Для скачивания GDAL
требуется доступ к GitHub. Не обновляйте подмодуль на master без новой проверки.
Для просмотра файлов имеется также снимок родительского репозитория в source/.

## Linux x64 (проверено)

Требования: GCC с C++17, CMake >= 3.20, make/ninja, рабочий PROJ (библиотека,
заголовки и proj.db). В эксперименте: GCC 14.2, CMake 4.5.1, PROJ 9.6.0.
Например, Debian/Ubuntu с установленными build-essential, cmake, libproj-dev,
proj-data:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
python3 tests/check_exports.py build/libmitab.so
readelf -d build/libmitab.so
```

Фактическая проверенная конфигурация была с -DCMAKE_CXX_FLAGS="-O0 -g0" и
явными PROJ_INCLUDE_DIR (checkout PROJ 9.6.0/src), PROJ_LIBRARY (системный
libproj.so.25); это не зависит от libgdal. Release/оптимизация ещё не проверены.
Переменная GDAL_DATA указывает на подходящие ресурсы GDAL (gcore/data и при
необходимости ogr/data); PROJ_DATA — на каталог proj.db. По умолчанию в
эксперименте встроен путь к gcore/data из локального checkout. Для
распространения использовать явный каталог данных.

## Windows x64 / Win32 (экспериментальная конфигурация, НЕ проверена)

Пример с Visual Studio 2022 и установленным vcpkg, из PowerShell:

```powershell
vcpkg install proj:x64-windows
cmake -S . -B build-x64 -G "Visual Studio 17 2022" -A x64 -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" -DVCPKG_TARGET_TRIPLET=x64-windows
cmake --build build-x64 --config Release --parallel
ctest --test-dir build-x64 -C Release --output-on-failure
python tests/check_exports.py build-x64/Release/mitab.dll
dumpbin /dependents build-x64/Release/mitab.dll
```

Для Win32: -A Win32, x86-windows и отдельный build-x86.
Предполагается, что DLL и данные PROJ найдены при запуске теста;
при необходимости добавить каталог vcpkg/installed/<triplet>/bin в PATH.
Можно использовать статический PROJ (и его зависимости), чтобы линковать
их непосредственно; это отдельный этап, не выполненный в эксперименте.

В MSVC CMake использует /Gy /Gw и /OPT:REF: принципиально нужно проверить
выбрасывание неиспользуемых функций и разрешение зависимостей. Linux
--gc-sections не гарантирует тот же результат в MSVC. Win32 имена:
_mitab_c_*@N; Win64 — mitab_c_*. Макрос MITAB_CAPI_BUILD определён только
при компиляции DLL; сигнатуры и числовые типы остались прежними.

## Профиль исходников

cmake/sources.cmake содержит точный список 123 TU GDAL для Linux:
21 MITAB, 49 OGR (включая 2 MITAB-файла проекций), 5 Generic OGR,
37 CPL, 3 GDAL Core, 8 vendored json-c. Плюс собственный mitab_capi.cpp
(124 TU всего).

manifests/:
- translation_units_linux.txt — точный список компилируемых файлов GDAL;
- headers_linux.txt — 123 реально включённых H/HPP GDAL по GCC depfiles;
- included_implementation_linux.txt — cpl_character_sets.c текстуально
  включён в другой TU, отдельно не компилируется;
- generated_headers_linux.txt — использованные сгенерированные заголовки;
- proj_headers_linux.txt — заголовки внешнего PROJ.

Это найденное замыкание для Linux/GCC и заданных параметров. Не доказано
глобальное математическое минимальное множество для всех платформ.
Некоторые TU содержат неиспользуемые функции. При линковке экспортируется
только C API и выбрасываются неиспользуемые секции. Профиль Windows
дополнительно включает два платформенных CPL-файла, заменяет UNIX VSI
на Win32 VSI; дальнейшие изменения определяются реальной линковкой.

### Как получен результат

1. Стартовая сборка — 170 TU, включая C API, с ZIP/ZLIB.
2. Убрано 38 TU пробными линковками с --no-undefined / --gc-sections,
   при неизменном MITAB и C API.
3. Убрано HAVE_LIBZ, отключены GZip/ZIP, minizip и gdal_thread_pool.
4. Повторная редукция убрала ещё 3 TU. Итого 124 TU.
5. Чистая сборка из нового build-final и CTest успешны. См. evidence/.
   cmake/minimize.py позволяет повторить редукцию для GNU link.txt.

## Почему нужны три файла Core

- gdalmajorobject.cpp: базовые методы GDALMajorObject для OGRLayer.
- gdalmultidomainmetadata.cpp: реализация метаданных базового объекта.
- gdalthreadsafedataset.cpp: OGRSpatialReference вызывает
  GDALThreadLocalDatasetCacheIsInDestruction(). Реализация взята как есть,
  ненужные функции растровых данных выбрасывает линковщик.

gdaldataset.cpp, gdaldriver.cpp, gdaldrivermanager.cpp, растровые драйверы,
OGR-драйверная регистрация и mitab_ogr_driver.cpp / mitab_ogr_datasource.cpp
не входят. gcore/gdal_priv.h и ряд заголовков нужны для объявления типов,
но это не означает компиляцию их реализаций.

Прочие необходимые модули: OGRLayer включает виртуальные функции Arrow
и SQL (ogrlayerarrow, swq); исходники JSON нужны из-за OGR/CPL. CPL VSI
включает собственные файловые обработчики. cpl_vsil_curl.cpp и
cpl_vsil_hdfs.cpp нужны из-за внутренних ссылок, но без CURL/HDFS они
компилируют штатные upstream-заглушки. Внешние CURL, HDFS, GEOS, ZLIB не
подключены непосредственно. Системный PROJ в эксперименте сам транзитивно
зависит от SQLite, TIFF, CURL, zlib и др.; MITAB их непосредственно не
линкует. Для меньшего пакета Windows собрать PROJ с минимальным набором
функций и предоставить proj.db.

## Адаптация C API

Используется старый оригинальный C API с ограниченными изменениями:
- конструкторы TABFile/MIFFile и SmartOpen получают nullptr GDALDataset;
- const-корректность OGRFeatureDefn, OGRSpatialReference;
- CreateFeature: OGRErr проверяется на OGRERR_NONE; запись добавляет объект,
  сбрасывая прежний FID, как в legacy MITAB;
- контролируется переполнение 32-битных FID/счётчика;
- заголовок распознаёт сборку/потребителя DLL, не меняя ABI сигнатур.

В данном пути не нужен GDALDataset-адаптер или собственные заглушки.
Весь новый glue — изменённый mitab_capi.cpp и CMake. Данные проекций
и lookup bounds берутся из оригинальных ogr/ogrmitabspatialref.cpp и
ogr/mitab_bounds.cpp.

## Что реально проверено

- строгое совпадение 93 имён экспортов ELF, отсутствуют лишние экспорты;
- динамическая линковка без libgdal, без прямого libz; только libproj и
  системные библиотеки;
- TAB/WGS84 и MIF/NonEarth, по три объекта: точка с атрибутами, MultiPolygon
  (два внешних кольца, два отверстия), текст; повторное открытие,
  координаты, значения, количество вершин и внутренних колец;
- UTF-8 на входе и выходе C API при WindowsCyrillic; запись байтов CP1251
  в DAT/MID/MIF, в том числе «ё»;
- ошибка записи в read-only таблицу, FID iteration.

## Ограничения, прежде чем использовать с Delphi

Это проверка переносимости движка и линковки, не полная поведенческая
совместимость всех 93 функций. Не проверены Win32/Win64, MSVC, Windows XP,
все разновидности объектов, все ошибки, TABView/TABSeamless, потоки,
полная совместимость CP1251 входа Delphi (сейчас UTF-8 при WindowsCyrillic),
расширенные параметры TABProjInfo и дополнительные CPL/OGR-экспорты старой
DLL. Унаследованные проблемы VB-буферов, времени жизни строк,
параметров проекций, проверок аргументов/исключений и владения геометрией
требуют отдельной работы. В исходнике остались старые реализации.
Не подменять рабочую DLL до сравнительных регрессионных тестов.
