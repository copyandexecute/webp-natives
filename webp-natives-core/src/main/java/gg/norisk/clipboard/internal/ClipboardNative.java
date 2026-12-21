package gg.norisk.clipboard.internal;

import gg.norisk.webp.WebPException;
import gg.norisk.webp.internal.NativeLoader;

public final class ClipboardNative {

    static {
        try {
            NativeLoader.load();
        } catch (WebPException e) {
            throw new ExceptionInInitializerError(e);
        }
    }

    private ClipboardNative() {}

    public static native boolean copyImageWindows(int[] argb, int width, int height, byte[] png);

    public static native boolean copyPngMacos(byte[] png);
}
