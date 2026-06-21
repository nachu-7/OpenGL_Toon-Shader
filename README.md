## OpenGL　Toon Shader

C++とOpenGLを使用して制作した、トゥーンシェーダのプロジェクトです。

## 概要

OBJモデルに対してライティングを行い、明るさを段階化することでアニメ調の見た目を表現しています。

## 実装内容

- OpenGLによる3D描画
- Model / View / Projection行列
- 法線ベクトルを使用したライティング
- Lambert反射
- 明るさの段階化
- OBJモデルの読み込み
- フルスクリーン切り替え

## 使用技術

- C++
- OpenGL
- GLFW
- GLAD
- GLM
- Visual Studio

概念の理解、デバッグの相談等にAIツールを利用しました。

## 参考資料(覚えてる範囲)

OpenGL学習
- https://tokoik.github.io/GLFWdraft.pdf
- https://learnopengl.com/Getting-started/OpenGL
- https://thebookofshaders.com/?lan=jp
- https://qiita.com/Aqua-218/items/a1f2eaaf1bc37b60a7e7
- https://qiita.com/upiscium/items/722ca42dcfea4b1b4326
  
トゥーンシェーダ
- https://www.lighthouse3d.com/tutorials/glsl-12-tutorial/toon-shading-version-i/
- https://code-c.hatenablog.com/entry/2014/03/14/193121
