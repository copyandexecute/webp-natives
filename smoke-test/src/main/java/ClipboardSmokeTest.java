import gg.norisk.clipboard.Clipboard;

import javax.imageio.ImageIO;
import java.awt.image.BufferedImage;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.nio.file.Files;

public class ClipboardSmokeTest {
    public static void main(String[] args) throws Exception {
        BufferedImage img = new BufferedImage(320, 180, BufferedImage.TYPE_INT_ARGB);
        for (int y = 0; y < img.getHeight(); y++) {
            for (int x = 0; x < img.getWidth(); x++) {
                int red = x < img.getWidth() / 2 ? 255 : 0;
                int blue = y < img.getHeight() / 2 ? 255 : 0;
                img.setRGB(x, y, 0xFF000000 | (red << 16) | (0x40 << 8) | blue);
            }
        }
        ByteArrayOutputStream png = new ByteArrayOutputStream();
        ImageIO.write(img, "png", png);
        File out = new File(args.length > 0 ? args[0] : "build/clipboard-smoke-test.png");
        Files.write(out.toPath(), png.toByteArray());
        boolean copied = Clipboard.copyPng(png.toByteArray());
        System.out.println("[clipboard] copyPng: " + copied + " (" + out.getAbsolutePath() + ")");
        if (!copied) System.exit(1);
    }
}
