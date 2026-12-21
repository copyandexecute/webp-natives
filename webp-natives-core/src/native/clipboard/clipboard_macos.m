#import <AppKit/AppKit.h>
#include <jni.h>

JNIEXPORT jboolean JNICALL Java_gg_norisk_clipboard_internal_ClipboardNative_copyPngMacos(
        JNIEnv* env, jclass cls, jbyteArray png) {
    (void)cls;
    if (!png) return JNI_FALSE;
    jsize size = (*env)->GetArrayLength(env, png);
    jbyte* bytes = (*env)->GetByteArrayElements(env, png, NULL);
    if (!bytes) return JNI_FALSE;

    BOOL ok = NO;
    @autoreleasepool {
        NSData* data = [NSData dataWithBytes:bytes length:(NSUInteger)size];
        NSImage* image = [[NSImage alloc] initWithData:data];
        NSData* tiff = [image TIFFRepresentation];
        [image release];
        NSPasteboard* pasteboard = [NSPasteboard generalPasteboard];
        [pasteboard clearContents];
        ok = [pasteboard setData:data forType:NSPasteboardTypePNG];
        if (ok && tiff) [pasteboard setData:tiff forType:NSPasteboardTypeTIFF];
    }

    (*env)->ReleaseByteArrayElements(env, png, bytes, JNI_ABORT);
    return ok ? JNI_TRUE : JNI_FALSE;
}
