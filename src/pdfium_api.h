#pragma once
#include <windows.h>
#include <cstdint>
#include <type_traits>

// Minimal PDFium C ABI types & function pointers for dynamic loading (pdfium.dll)
typedef void* FPDF_DOCUMENT;
typedef void* FPDF_PAGE;
typedef void* FPDF_BITMAP;
typedef void* FPDF_TEXTPAGE;
typedef void* FPDF_SCHHANDLE;
typedef void* FPDF_BOOKMARK;
typedef void* FPDF_DEST;
typedef const char* FPDF_BYTESTRING;
typedef const unsigned short* FPDF_WIDESTRING;
typedef int FPDF_BOOL;

// Bitmap formats
#define FPDFBitmap_Unknown 0
#define FPDFBitmap_Gray 1
#define FPDFBitmap_BGR 2
#define FPDFBitmap_BGRx 3
#define FPDFBitmap_BGRA 4

// Render flags
#define FPDF_ANNOT 0x01
#define FPDF_LCD_TEXT 0x02
#define FPDF_NO_NATIVETEXT 0x04
#define FPDF_GRAYSCALE 0x08
#define FPDF_REVERSE_BYTE_ORDER 0x10

// Search flags
#define FPDF_MATCHCASE 0x00000001
#define FPDF_MATCHWHOLEWORD 0x00000002

struct FPDF_LIBRARY_CONFIG {
    int version;
    const char** m_pUserFontPaths;
    void* m_pIsolate;
    unsigned int m_v8EmbedderSlot;
    void* m_pPlatform;
    unsigned int m_RendererType;
};

// ABI from PDFium public/fpdf_progressive.h (interface version 1).
struct IFSDK_PAUSE {int version; FPDF_BOOL (*NeedToPauseNow)(IFSDK_PAUSE*); void* user;};

struct PdfiumAPI {
    HMODULE hDll = nullptr;

    void (*InitLibraryWithConfig)(const FPDF_LIBRARY_CONFIG* config) = nullptr;
    void (*InitLibrary)() = nullptr;
    void (*DestroyLibrary)() = nullptr;

    FPDF_DOCUMENT (*LoadDocument)(FPDF_BYTESTRING file_path, FPDF_BYTESTRING password) = nullptr;
    unsigned long (*GetLastError)() = nullptr;
    void (*CloseDocument)(FPDF_DOCUMENT document) = nullptr;
    int (*GetPageCount)(FPDF_DOCUMENT document) = nullptr;
    int (*GetPageSizeByIndex)(FPDF_DOCUMENT document, int page_index, double* width, double* height) = nullptr;

    FPDF_PAGE (*LoadPage)(FPDF_DOCUMENT document, int page_index) = nullptr;
    void (*ClosePage)(FPDF_PAGE page) = nullptr;
    double (*GetPageWidth)(FPDF_PAGE page) = nullptr;
    double (*GetPageHeight)(FPDF_PAGE page) = nullptr;

    FPDF_BITMAP (*BitmapCreate)(int width, int height, int alpha) = nullptr;
    void (*BitmapFillRect)(FPDF_BITMAP bitmap, int left, int top, int width, int height, unsigned long color) = nullptr;
    void* (*BitmapGetBuffer)(FPDF_BITMAP bitmap) = nullptr;
    int (*BitmapGetStride)(FPDF_BITMAP bitmap) = nullptr;
    void (*BitmapDestroy)(FPDF_BITMAP bitmap) = nullptr;

    void (*RenderPageBitmap)(FPDF_BITMAP bitmap, FPDF_PAGE page, int start_x, int start_y, int size_x, int size_y, int rotate, int flags) = nullptr;
    int (*RenderStart)(FPDF_BITMAP,FPDF_PAGE,int,int,int,int,int,int,IFSDK_PAUSE*)=nullptr;
    int (*RenderContinue)(FPDF_PAGE,IFSDK_PAUSE*)=nullptr;
    void (*RenderClose)(FPDF_PAGE)=nullptr;
    FPDF_BOOL (*DeviceToPage)(FPDF_PAGE page, int start_x, int start_y, int size_x, int size_y, int rotate, int device_x, int device_y, double* page_x, double* page_y) = nullptr;
    FPDF_BOOL (*PageToDevice)(FPDF_PAGE page, int start_x, int start_y, int size_x, int size_y, int rotate, double page_x, double page_y, int* device_x, int* device_y) = nullptr;

    // Text & Search
    FPDF_TEXTPAGE (*TextLoadPage)(FPDF_PAGE page) = nullptr;
    void (*TextClosePage)(FPDF_TEXTPAGE text_page) = nullptr;
    int (*TextCountChars)(FPDF_TEXTPAGE text_page) = nullptr;
    int (*TextGetText)(FPDF_TEXTPAGE text_page, int start_index, int count, unsigned short* result) = nullptr;
    FPDF_BOOL (*TextGetCharBox)(FPDF_TEXTPAGE text_page, int index, double* left, double* right, double* bottom, double* top) = nullptr;
    int (*TextGetCharIndexAtPos)(FPDF_TEXTPAGE text_page, double x, double y, double xTolerance, double yTolerance) = nullptr;
    int (*TextCountRects)(FPDF_TEXTPAGE text_page, int start_index, int count) = nullptr;
    FPDF_BOOL (*TextGetRect)(FPDF_TEXTPAGE text_page, int rect_index, double* left, double* top, double* right, double* bottom) = nullptr;
    FPDF_SCHHANDLE (*TextFindStart)(FPDF_TEXTPAGE text_page, FPDF_WIDESTRING findwhat, unsigned long flags, int start_index) = nullptr;
    FPDF_BOOL (*TextFindNext)(FPDF_SCHHANDLE handle) = nullptr;
    FPDF_BOOL (*TextFindPrev)(FPDF_SCHHANDLE handle) = nullptr;
    int (*TextGetSchResultIndex)(FPDF_SCHHANDLE handle) = nullptr;
    int (*TextGetSchCount)(FPDF_SCHHANDLE handle) = nullptr;
    void (*TextFindClose)(FPDF_SCHHANDLE handle) = nullptr;

    // Bookmarks / Outline
    FPDF_BOOKMARK (*BookmarkGetFirstChild)(FPDF_DOCUMENT document, FPDF_BOOKMARK bookmark) = nullptr;
    FPDF_BOOKMARK (*BookmarkGetNextSibling)(FPDF_DOCUMENT document, FPDF_BOOKMARK bookmark) = nullptr;
    unsigned long (*BookmarkGetTitle)(FPDF_BOOKMARK bookmark, void* buffer, unsigned long buflen) = nullptr;
    FPDF_DEST (*BookmarkGetDest)(FPDF_DOCUMENT document, FPDF_BOOKMARK bookmark) = nullptr;
    int (*DestGetDestPageIndex)(FPDF_DOCUMENT document, FPDF_DEST dest) = nullptr;

    bool Load(const wchar_t* dllPath = L"pdfium.dll") {
        hDll = LoadLibraryW(dllPath);
        if (!hDll) return false;

        auto load = [&](auto& fn, const char* name) {
            using FnType = std::remove_reference_t<decltype(fn)>;
            fn = reinterpret_cast<FnType>(GetProcAddress(hDll, name));
            return fn != nullptr;
        };

        bool ok = true;
        load(InitLibraryWithConfig, "FPDF_InitLibraryWithConfig");
        load(InitLibrary, "FPDF_InitLibrary");
        ok &= load(DestroyLibrary, "FPDF_DestroyLibrary");
        ok &= load(LoadDocument, "FPDF_LoadDocument");
        load(GetLastError, "FPDF_GetLastError");
        ok &= load(CloseDocument, "FPDF_CloseDocument");
        ok &= load(GetPageCount, "FPDF_GetPageCount");
        ok &= load(GetPageSizeByIndex, "FPDF_GetPageSizeByIndex");
        ok &= load(LoadPage, "FPDF_LoadPage");
        ok &= load(ClosePage, "FPDF_ClosePage");
        load(GetPageWidth, "FPDF_GetPageWidth");
        load(GetPageHeight, "FPDF_GetPageHeight");
        ok &= load(BitmapCreate, "FPDFBitmap_Create");
        ok &= load(BitmapFillRect, "FPDFBitmap_FillRect");
        ok &= load(BitmapGetBuffer, "FPDFBitmap_GetBuffer");
        ok &= load(BitmapGetStride, "FPDFBitmap_GetStride");
        ok &= load(BitmapDestroy, "FPDFBitmap_Destroy");
        ok &= load(RenderPageBitmap, "FPDF_RenderPageBitmap");
        load(RenderStart,"FPDF_RenderPageBitmap_Start");
        load(RenderContinue,"FPDF_RenderPage_Continue");
        load(RenderClose,"FPDF_RenderPage_Close");
        load(DeviceToPage, "FPDF_DeviceToPage");
        load(PageToDevice, "FPDF_PageToDevice");

        load(TextLoadPage, "FPDFText_LoadPage");
        load(TextClosePage, "FPDFText_ClosePage");
        load(TextCountChars, "FPDFText_CountChars");
        load(TextGetText, "FPDFText_GetText");
        load(TextGetCharBox, "FPDFText_GetCharBox");
        load(TextGetCharIndexAtPos, "FPDFText_GetCharIndexAtPos");
        load(TextCountRects, "FPDFText_CountRects");
        load(TextGetRect, "FPDFText_GetRect");
        load(TextFindStart, "FPDFText_FindStart");
        load(TextFindNext, "FPDFText_FindNext");
        load(TextFindPrev, "FPDFText_FindPrev");
        load(TextGetSchResultIndex, "FPDFText_GetSchResultIndex");
        load(TextGetSchCount, "FPDFText_GetSchCount");
        load(TextFindClose, "FPDFText_FindClose");

        load(BookmarkGetFirstChild, "FPDFBookmark_GetFirstChild");
        load(BookmarkGetNextSibling, "FPDFBookmark_GetNextSibling");
        load(BookmarkGetTitle, "FPDFBookmark_GetTitle");
        load(BookmarkGetDest, "FPDFBookmark_GetDest");
        load(DestGetDestPageIndex, "FPDFDest_GetDestPageIndex");

        if (!ok || (!InitLibrary && !InitLibraryWithConfig)) {
            FreeLibrary(hDll);
            hDll = nullptr;
            return false;
        }

        if (InitLibraryWithConfig) {
            FPDF_LIBRARY_CONFIG cfg{};
            cfg.version = 2;
            InitLibraryWithConfig(&cfg);
        } else {
            InitLibrary();
        }
        return true;
    }

    void Unload() {
        if (hDll) {
            if (DestroyLibrary) DestroyLibrary();
            FreeLibrary(hDll);
            hDll = nullptr;
        }
    }
};
