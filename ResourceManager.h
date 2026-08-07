#pragma once
#include <graphics.h>
//这个头文件定义了一个资源管理器类(ResourceManager)，用于加载和绘制带有透明背景的BMP图像。它包含了一个结构体ProcessedImage，用于存储原始图像和加载状态，以及三个静态成员函数：LoadTransparentBmp用于加载带有透明背景的BMP图像，DrawTransparent用于在屏幕上绘制带有透明背景的图像，DrawTransparentImage用于在屏幕上绘制带有透明背景的图像，同时处理透明键的颜色。
struct ProcessedImage {
    IMAGE original;
    bool loaded;

    ProcessedImage() : loaded(false) {}
};

class ResourceManager {
    // 资源管理器类，用于加载和绘制带有透明背景的BMP图像
public:
    static bool LoadTransparentBmp(ProcessedImage& image, const wchar_t* filename);
    static void DrawTransparent(const ProcessedImage& image, int x, int y, int width, int height);
    static void DrawTransparentImage(const IMAGE& image, int x, int y, int width, int height);
};
