#include "ResourceManager.h"
#include "GameConfig.h"
#include <wingdi.h>
//这个库是Windows图形设备接口(GDI)的核心头文件，提供了用于绘制图形和处理图像的函数和数据类型。
#include <stdlib.h>
//这个文件主要处理游戏资源的加载和绘制，特别是带有透明背景的BMP图像。
// 它包含了一个资源管理器类(ResourceManager)，用于加载BMP图像并在屏幕上绘制这些图像，同时处理透明键的归一化，以确保透明处理的一致性。
#pragma comment(lib, "msimg32.lib")

static void NormalizeTransparentKey(IMAGE& image) {
    //这里是将图像中的接近透明键的像素归一化为精确的透明键值，以确保透明处理的一致性。
    const int width = image.getwidth();
    const int height = image.getheight();
    DWORD* pixels = GetImageBuffer(&image);
    const int keyR = GetRValue(TRANSPARENT_KEY);
    const int keyG = GetGValue(TRANSPARENT_KEY);
    const int keyB = GetBValue(TRANSPARENT_KEY);
    const DWORD exactKeyPixel = ((DWORD)keyB << 16) | ((DWORD)keyG << 8) | (DWORD)keyR;

    for (int i = 0; i < width * height; ++i) {
        const int r = (int)(pixels[i] & 0xff);
        const int g = (int)((pixels[i] >> 8) & 0xff);
        const int b = (int)((pixels[i] >> 16) & 0xff);
        const int diff = abs(r - keyR) + abs(g - keyG) + abs(b - keyB);
        if (diff <= 35) pixels[i] = exactKeyPixel;
    }
}

bool ResourceManager::LoadTransparentBmp(ProcessedImage& image, const wchar_t* filename) {
	//这个函数用于加载带有透明背景的BMP图像。它首先尝试从指定的文件名加载图像，如果加载失败或图像尺寸无效，则返回false。
    // 然后，它调用NormalizeTransparentKey函数，将图像中接近透明键的像素归一化为精确的透明键值，以确保透明处理的一致性。
    // 最后，设置图像的加载状态为true，并返回true表示加载成功。
    loadimage(&image.original, filename);
    const int width = image.original.getwidth();
    const int height = image.original.getheight();
    if (width <= 0 || height <= 0) {
        image.loaded = false;
        return false;
    }
    
    // TransparentBlt needs an exact color-key match. Some BMP backgrounds have tiny color drift,
	// 这是因为透明键的颜色可能会在BMP文件中出现微小的色差，导致透明处理不一致。
    // so we normalize near RGB(185,122,86) pixels to the exact key once after loading.
	//这里是将图像中的接近透明键的像素归一化为精确的透明键值，以确保透明处理的一致性。
    NormalizeTransparentKey(image.original);
	//上面的注释说明了BMP文件必须包含完整的单帧图像，因此在这里不进行源裁剪。
    image.loaded = true;
    return true;
}

void ResourceManager::DrawTransparent(const ProcessedImage& image, int x, int y, int width, int height) {
	//用于在屏幕上绘制带有透明背景的图像。它首先检查图像是否已加载，如果未加载，则直接返回。然后，它调用DrawTransparentImage函数，将图像绘制到指定的位置和
    if (!image.loaded) return;
    DrawTransparentImage(image.original, x, y, width, height);
}

void ResourceManager::DrawTransparentImage(const IMAGE& image, int x, int y, int width, int height) {
	//用于在屏幕上绘制带有透明背景的图像。它使用Windows GDI函数TransparentBlt，
    // 将源图像绘制到目标设备上下文中，同时处理透明键的颜色，使得指定颜色的像素在绘制时被视为透明，从而实现图像的透明效果。
    TransparentBlt(
        GetImageHDC(NULL), x, y, width, height,
        GetImageHDC(&image), 0, 0,
        image.getwidth(), image.getheight(),
        TRANSPARENT_KEY
    );
}
