import sys
import base64
from PIL import Image
from io import BytesIO
from zai import ZhipuAiClient

def bmp_to_jpg_base64(bmp_path, quality=85, max_size=(1024, 1024)):
    """
    将BMP图片转换为JPG格式并编码为base64
    
    参数:
        bmp_path: BMP文件路径
        quality: JPG质量 (1-100)
        max_size: 最大尺寸 (宽, 高)，保持宽高比
    
    返回:
        base64编码的JPG图片字符串
    """
    try:
        # 打开BMP图片
        with Image.open(bmp_path) as img:
            print(f"原始图片信息: 格式={img.format}, 尺寸={img.size}, 模式={img.mode}")
            
            # 如果图片有alpha通道（RGBA或LA模式），转换为RGB
            if img.mode in ('RGBA', 'LA', 'P'):
                # 创建白色背景
                background = Image.new('RGB', img.size, (255, 255, 255))
                # 如果是P模式（调色板），先转换为RGBA
                if img.mode == 'P':
                    img = img.convert('RGBA')
                # 将原始图片粘贴到背景上
                if img.mode == 'RGBA':
                    background.paste(img, mask=img.split()[-1])  # 使用alpha通道作为mask
                else:
                    background.paste(img)
                img = background
            elif img.mode != 'RGB':
                img = img.convert('RGB')
            
            # 调整图片大小（如果需要）
            img.thumbnail(max_size, Image.Resampling.LANCZOS)
            print(f"转换后尺寸: {img.size}")
            
            # 保存到内存缓冲区
            buffer = BytesIO()
            img.save(buffer, format='JPEG', quality=quality, optimize=True)
            buffer.seek(0)
            
            # 编码为base64
            base64_str = base64.b64encode(buffer.read()).decode('utf-8')
            print(f"JPG Base64长度: {len(base64_str)} 字符")
            
            return base64_str
            
    except FileNotFoundError:
        print(f"错误：图片文件 '{bmp_path}' 未找到")
        return None
    except Exception as e:
        print(f"转换图片时出错: {e}")
        return None

# 主程序
if __name__ == "__main__":
    print(sys.argv[1])
    

    # 初始化客户端
        # TODO: 替换为你的有效API密钥
        # 正确的API密钥应该从智谱AI开放平台获取：https://open.bigmodel.cn/
    client = ZhipuAiClient(api_key="042ee62ba2184ab5ae05c2ce8c6b3e04.dTw4TQNHewLkvItk")
    
    # 转换BMP为JPG并编码
    bmp_path = sys.argv[1]
    base64_image = bmp_to_jpg_base64(bmp_path, quality=85, max_size=(1024, 1024))
    
    if not base64_image:
        print("图片转换失败，程序退出")
        exit(1)
    
    # 调用API
    print("\n正在调用智谱AI API...")
    response = client.chat.completions.create(
        model="glm-4.6v-flash",  # 注意：视觉模型可能是 "glm-4v" 而不是 "glm-4.6v"
        messages=[
            {
                "role": "user",
                "content": [
                    {
                        "type": "text",
                        "text": """请简单描述这张来自SeedRise游戏（类似Sandspiel的沙盒像素创造游戏）的用户画作。你的回复中应只包含描述，不要加入其他内容。
描述请包括：
1. 整体画面主题和场景
2. 使用的颜色和配色方案
3. 主要元素和构图布局
4. 可能的创意或故事性表达
5. 风格特点（如像素艺术风格等）
请给出简要的描述。"""
                    },
                    {
                        "type": "image_url",
                        "image_url": {
                            # 使用正确的MIME类型
                            "url": f"data:image/jpeg;base64,{base64_image}"
                        }
                    }
                ]
            }
        ],
        max_tokens=500
    )
        
    print("\n" + "="*50)
    print("API响应成功！")
    print("="*50)
    print("\n图片描述：")
    print(response.choices[0].message.content)
    # 修改文件写入部分
    content = response.choices[0].message.content.strip()  # 去除首尾空白
    with open(bmp_path + ".txt", "w") as file:
        file.write(content)
