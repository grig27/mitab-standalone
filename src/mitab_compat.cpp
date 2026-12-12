// Standalone MITAB has no GDAL raster dataset cache.

bool GDALThreadLocalDatasetCacheIsInDestruction()
{
    return false;
}
// MITAB_STANDALONE_UNSUPPORTED_API

#include "cpl_error.h"
#include "ogr_api.h"
#include "gdal.h"

extern "C" OGRGeometryH OGR_G_CreateFromGML(
    const char* pszGML)
{
    (void)pszGML;

    CPLError(
        CE_Failure,
        CPLE_NotSupported,
        "GML import is not supported by standalone MITAB");

    return nullptr;
}

extern "C" int CPL_STDCALL GDALGeneralCmdLineProcessor(
    int argc,
    char*** ppapszArgv,
    int nOptions)
{
    (void)argc;
    (void)ppapszArgv;
    (void)nOptions;

    CPLError(
        CE_Failure,
        CPLE_NotSupported,
        "GDAL command line processing is not supported "
        "by standalone MITAB");

    return -1;
}
