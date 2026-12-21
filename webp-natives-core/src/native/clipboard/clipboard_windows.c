#include <windows.h>
#include <jni.h>
#include <string.h>

#define MAX_SIDE 32768
#define OPEN_ATTEMPTS 10

static HGLOBAL copy_to_global(const void* data, SIZE_T size) {
    HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, size);
    if (!mem) return NULL;
    void* dst = GlobalLock(mem);
    if (!dst) {
        GlobalFree(mem);
        return NULL;
    }
    memcpy(dst, data, size);
    GlobalUnlock(mem);
    return mem;
}

static HGLOBAL dibv5_from_argb(const jint* argb, jint width, jint height) {
    SIZE_T row_bytes = (SIZE_T)width * 4;
    SIZE_T pixel_bytes = row_bytes * (SIZE_T)height;
    HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, sizeof(BITMAPV5HEADER) + pixel_bytes);
    if (!mem) return NULL;
    BITMAPV5HEADER* header = (BITMAPV5HEADER*)GlobalLock(mem);
    if (!header) {
        GlobalFree(mem);
        return NULL;
    }
    ZeroMemory(header, sizeof(BITMAPV5HEADER));
    header->bV5Size = sizeof(BITMAPV5HEADER);
    header->bV5Width = width;
    header->bV5Height = height;
    header->bV5Planes = 1;
    header->bV5BitCount = 32;
    header->bV5Compression = BI_BITFIELDS;
    header->bV5SizeImage = (DWORD)pixel_bytes;
    header->bV5RedMask = 0x00FF0000;
    header->bV5GreenMask = 0x0000FF00;
    header->bV5BlueMask = 0x000000FF;
    header->bV5AlphaMask = 0xFF000000;
    header->bV5CSType = LCS_sRGB;
    header->bV5Intent = LCS_GM_IMAGES;

    BYTE* pixels = (BYTE*)(header + 1);
    for (jint y = 0; y < height; y++) {
        memcpy(pixels + (SIZE_T)(height - 1 - y) * row_bytes, argb + (SIZE_T)y * width, row_bytes);
    }
    GlobalUnlock(mem);
    return mem;
}

static BOOL open_clipboard(HWND owner) {
    for (int attempt = 0; attempt < OPEN_ATTEMPTS; attempt++) {
        if (OpenClipboard(owner)) return TRUE;
        Sleep(20);
    }
    return FALSE;
}

static BOOL publish(HGLOBAL* dib, HGLOBAL* png) {
    HWND owner = CreateWindowExW(0, L"STATIC", NULL, 0, 0, 0, 0, 0, HWND_MESSAGE, NULL, NULL, NULL);
    if (!owner) return FALSE;
    BOOL ok = FALSE;
    if (open_clipboard(owner)) {
        if (EmptyClipboard() && SetClipboardData(CF_DIBV5, *dib)) {
            *dib = NULL;
            ok = TRUE;
            UINT png_format = RegisterClipboardFormatW(L"PNG");
            if (png_format && SetClipboardData(png_format, *png)) *png = NULL;
        }
        CloseClipboard();
    }
    DestroyWindow(owner);
    return ok;
}

JNIEXPORT jboolean JNICALL Java_gg_norisk_clipboard_internal_ClipboardNative_copyImageWindows(
        JNIEnv* env, jclass cls, jintArray argb, jint width, jint height, jbyteArray png) {
    (void)cls;
    if (!argb || !png || width <= 0 || height <= 0 || width > MAX_SIDE || height > MAX_SIDE) return JNI_FALSE;
    if ((*env)->GetArrayLength(env, argb) < width * height) return JNI_FALSE;

    jint* pixels = (*env)->GetIntArrayElements(env, argb, NULL);
    if (!pixels) return JNI_FALSE;
    HGLOBAL dib = dibv5_from_argb(pixels, width, height);
    (*env)->ReleaseIntArrayElements(env, argb, pixels, JNI_ABORT);

    jsize png_size = (*env)->GetArrayLength(env, png);
    jbyte* png_bytes = (*env)->GetByteArrayElements(env, png, NULL);
    HGLOBAL png_mem = png_bytes ? copy_to_global(png_bytes, (SIZE_T)png_size) : NULL;
    if (png_bytes) (*env)->ReleaseByteArrayElements(env, png, png_bytes, JNI_ABORT);

    BOOL ok = dib && png_mem && publish(&dib, &png_mem);
    if (dib) GlobalFree(dib);
    if (png_mem) GlobalFree(png_mem);
    return ok ? JNI_TRUE : JNI_FALSE;
}
