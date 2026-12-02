#include <windows.h>
#include <iostream>
#define _CRT_SECURE_NO_WARNINGS

bool CaptureWindow(HWND hwnd, const char* filename) {
	// 获取窗口尺寸
	RECT rect;
	GetWindowRect(hwnd, &rect);
	int width = rect.right - rect.left;
	int height = rect.bottom - rect.top;

	// 创建设备上下文和位图
	HDC hWindowDC = GetWindowDC(hwnd);
	HDC hMemDC = CreateCompatibleDC(hWindowDC);
	HBITMAP hBitmap = CreateCompatibleBitmap(hWindowDC, width, height);
	SelectObject(hMemDC, hBitmap);

	// 复制窗口内容到位图
	BitBlt(hMemDC, -11, -45, width, height, hWindowDC, 0, 0, SRCCOPY);

	// 准备BMP文件结构
	BITMAPFILEHEADER bfh = { 0 };
	BITMAPINFOHEADER bih = { 0 };
	bih.biSize = sizeof(BITMAPINFOHEADER);
	bih.biWidth = 1600;
	bih.biHeight = -1200;
	bih.biPlanes = 1;
	bih.biBitCount = 24;
	bih.biCompression = BI_RGB;

	// 计算图像数据大小并获取像素数据
	int lineSize = (1600 * 3 + 3) & ~3;
	int imageSize = lineSize * 1200;
	BYTE* data = new BYTE[imageSize];
	GetDIBits(hMemDC, hBitmap, 0, 1200, data, (BITMAPINFO*)&bih, DIB_RGB_COLORS);
	
	// 写入BMP文件
	FILE* fp;
	errno_t err;
	err = fopen_s(&fp, filename, "wb");
	bfh.bfType = 0x4D42;
	bfh.bfOffBits = sizeof(bfh) + sizeof(bih);
	bfh.bfSize = bfh.bfOffBits + imageSize;
	fwrite(&bfh, sizeof(bfh), 1, fp);
	fwrite(&bih, sizeof(bih), 1, fp);
	fwrite(data, imageSize, 1, fp);
	fclose(fp);

	// 清理资源
	delete[] data;
	DeleteObject(hBitmap);
	DeleteDC(hMemDC);
	ReleaseDC(hwnd, hWindowDC);
	return true;
}
bool CaptureCurrentWindow(const std::string& filename) {
	HWND hwnd = GetForegroundWindow();
	if (hwnd) CaptureWindow(hwnd, filename.c_str());
	return true;
}