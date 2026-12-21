package gg.norisk.clipboard;

import gg.norisk.clipboard.internal.ClipboardNative;
import gg.norisk.webp.internal.NativeLoader;

import javax.imageio.ImageIO;
import java.awt.image.BufferedImage;
import java.io.ByteArrayInputStream;
import java.io.IOException;
import java.io.OutputStream;
import java.util.concurrent.TimeUnit;

public final class Clipboard {

    private static final long TOOL_TIMEOUT_SECONDS = 10;

    private Clipboard() {}

    public static boolean copyPng(byte[] png) {
        String os = NativeLoader.detectOs();
        if (os.equals("windows")) return copyWindows(png);
        if (os.equals("macos")) return NativeLoader.tryLoad() && ClipboardNative.copyPngMacos(png);
        return copyWithTool(png, "wl-copy", "--type", "image/png")
            || copyWithTool(png, "xclip", "-selection", "clipboard", "-t", "image/png");
    }

    private static boolean copyWindows(byte[] png) {
        if (!NativeLoader.tryLoad()) return false;
        BufferedImage image;
        try {
            image = ImageIO.read(new ByteArrayInputStream(png));
        } catch (IOException e) {
            return false;
        }
        if (image == null) return false;
        int width = image.getWidth();
        int height = image.getHeight();
        int[] argb = image.getRGB(0, 0, width, height, null, 0, width);
        return ClipboardNative.copyImageWindows(argb, width, height, png);
    }

    private static boolean copyWithTool(byte[] input, String... command) {
        try {
            Process process = new ProcessBuilder(command).start();
            try (OutputStream stdin = process.getOutputStream()) {
                stdin.write(input);
            }
            boolean finished = process.waitFor(TOOL_TIMEOUT_SECONDS, TimeUnit.SECONDS);
            if (!finished) process.destroyForcibly();
            return finished && process.exitValue() == 0;
        } catch (IOException e) {
            return false;
        } catch (InterruptedException e) {
            Thread.currentThread().interrupt();
            return false;
        }
    }
}
