#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

// シェーダファイルのパス関係
const std::string OUTLINE_VERT_PATH = "outline.vert";
const std::string OUTLINE_FRAG_PATH = "outline.frag";
const std::string TOON_VERT_PATH = "toon.vert";
const std::string TOON_FRAG_PATH = "toon.frag";
const std::string LIGHT_CUBE_VERT_PATH = "lighting_cube.vert";
const std::string LIGHT_CUBE_FRAG_PATH = "lighting_cube.frag";
const std::string MODEL_PATH = "suzanne.obj";
// 画面サイズ
// 録画用にサイズ変更　デバッグは800 600推奨
const int SCR_WIDTH = 1280;
const int SCR_HEIGHT = 720;
// フルスクリーンウィンドウ関係
bool isFullscreen = false;
bool fullscreenKeyPressed = true;
int windowedX = 100;
int windowedY = 100;
int windowedWidth = SCR_WIDTH;
int windowedHeight = SCR_HEIGHT;
// カメラ初期位置関係
glm::vec3 cameraPos = glm::vec3(0.0f, 0.0f, 5.0f);
glm::vec3 cameraFront = glm::vec3(0.0f, 0.0f, -1.0f);
glm::vec3 cameraUp = glm::vec3(0.0f, 1.0f, 0.0f);
// カメラマウス操作関係
bool firstMouse = true;
float yaw = -90.0f;
float pitch = 0.0f;
float lastX = SCR_WIDTH / 2.0;
float lastY = SCR_HEIGHT / 2.0;
float fov = 45.0f;
// フレーム時間管理
float deltaTime = 0.0f;
float lastFrame = 0.0f;
// ライト位置
glm::vec3 lightPos(1.2f, 1.0f, 2.0f);

// OBJ用補助構造体
struct OBJIndex {
   int positionIndex = -1;
   int normalIndex = -1;
};

// 処理関数
void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void processInput(GLFWwindow* window);
void toggleFullscreen(GLFWwindow* window);
std::string loadShaderSource(const std::string& path);
GLuint createShaderProgram(const std::string& vertexPath, const std::string& fragmentPath);
OBJIndex parseOBJIndex(const std::string& token);
bool loadOBJ(const std::string& path, std::vector<float>& outVertices);


int main() {
   // GLFW初期化
   if (!glfwInit()) {
	  std::cout << "Failed to initialize GLFW" << std::endl;
	  return -1;
   }

   // OpenGLバージョン設定
   glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
   glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
   glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

   // ウィンドウ作成
   GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "GLFW", nullptr, nullptr);
   if (!window) {
	  std::cout << "Failed to create GLFW window" << std::endl;
	  glfwTerminate();
	  return -1;
   }

   // 作成したウィンドウのOpenGLコンテキストを有効化
   glfwMakeContextCurrent(window);
   // コールバック関数
   glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
   glfwSetCursorPosCallback(window, mouse_callback);
   glfwSetScrollCallback(window, scroll_callback);
   // マウスカーソル読み込み
   glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

   // GLAD初期化
   if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
	  std::cout << "Failed to initialize GLAD" << std::endl;
	  return -1;
   }

   // ビューポートの設定
   glViewport(0, 0, SCR_WIDTH, SCR_HEIGHT);

   // デプステスト有効化
   glEnable(GL_DEPTH_TEST);
   // カリング有効化
   glEnable(GL_CULL_FACE);
   glCullFace(GL_BACK);
   glFrontFace(GL_CCW);

   // アウトラインシェーダプログラムの作成
   GLuint outlineShader = createShaderProgram(OUTLINE_VERT_PATH, OUTLINE_FRAG_PATH);
   if (!outlineShader) {
	  glfwTerminate();
	  return -1;
   }

   // トゥーンシェーダープログラムの作成
   GLuint toonShader = createShaderProgram(TOON_VERT_PATH, TOON_FRAG_PATH);
   if (!toonShader) {
	  glfwTerminate();
	  return -1;
   }

   // 光源シェーダープログラムの作成
   GLuint lightCubeShader = createShaderProgram(LIGHT_CUBE_VERT_PATH, LIGHT_CUBE_FRAG_PATH);
   if (!lightCubeShader) {
	  glfwTerminate();
	  return -1;
   }

   // OBJモデルの読み込み
   std::vector<float> modelVertices;
   if (!loadOBJ(MODEL_PATH, modelVertices)) {
	  glfwTerminate();
	  return -1;
   }

   // OBJモデル頂点数
   GLsizei modelVertexCount = static_cast<GLsizei>(modelVertices.size() / 6);

   // OBJモデル用のVAO, VBO
   GLuint modelVAO, modelVBO;
   glGenVertexArrays(1, &modelVAO);
   glGenBuffers(1, &modelVBO);
   // VAOの設定
   glBindVertexArray(modelVAO);
   // VBOの設定
   glBindBuffer(GL_ARRAY_BUFFER, modelVBO);
   glBufferData(GL_ARRAY_BUFFER, modelVertices.size() * sizeof(float), modelVertices.data(), GL_STATIC_DRAW);
   // 頂点属性の設定
   glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
   glEnableVertexAttribArray(0);
   // 法線属性の設定
   glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
   glEnableVertexAttribArray(1);
   glBindVertexArray(0);


   // 光源用キューブ頂点データ
   float cubeVertices[] = {
	  -0.5f, -0.5f, -0.5f,
	   0.5f, -0.5f, -0.5f,
	   0.5f,  0.5f, -0.5f,
	   0.5f,  0.5f, -0.5f,
	  -0.5f,  0.5f, -0.5f,
	  -0.5f, -0.5f, -0.5f,

	  -0.5f, -0.5f,  0.5f,
	   0.5f, -0.5f,  0.5f,
	   0.5f,  0.5f,  0.5f,
	   0.5f,  0.5f,  0.5f,
	  -0.5f,  0.5f,  0.5f,
	  -0.5f, -0.5f,  0.5f,

	  -0.5f,  0.5f,  0.5f,
	  -0.5f,  0.5f, -0.5f,
	  -0.5f, -0.5f, -0.5f,
	  -0.5f, -0.5f, -0.5f,
	  -0.5f, -0.5f,  0.5f,
	  -0.5f,  0.5f,  0.5f,

	   0.5f,  0.5f,  0.5f,
	   0.5f,  0.5f, -0.5f,
	   0.5f, -0.5f, -0.5f,
	   0.5f, -0.5f, -0.5f,
	   0.5f, -0.5f,  0.5f,
	   0.5f,  0.5f,  0.5f,

	  -0.5f, -0.5f, -0.5f,
	   0.5f, -0.5f, -0.5f,
	   0.5f, -0.5f,  0.5f,
	   0.5f, -0.5f,  0.5f,
	  -0.5f, -0.5f,  0.5f,
	  -0.5f, -0.5f, -0.5f,

	  -0.5f,  0.5f, -0.5f,
	   0.5f,  0.5f, -0.5f,
	   0.5f,  0.5f,  0.5f,
	   0.5f,  0.5f,  0.5f,
	  -0.5f,  0.5f,  0.5f,
	  -0.5f,  0.5f, -0.5f
   };

   // 光源キューブ用のVAO, VBO
   GLuint lightCubeVAO, lightCubeVBO;
   glGenVertexArrays(1, &lightCubeVAO);
   glGenBuffers(1, &lightCubeVBO);
   // VAOの設定
   glBindVertexArray(lightCubeVAO);
   // VBOの設定
   glBindBuffer(GL_ARRAY_BUFFER, lightCubeVBO);
   glBufferData(GL_ARRAY_BUFFER, sizeof(cubeVertices), cubeVertices, GL_STATIC_DRAW);
   // 頂点属性の設定
   glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
   glEnableVertexAttribArray(0);
   glBindVertexArray(0);

   // アウトラインシェーダのUniformLocation取得
   GLint outlineModelLoc = glGetUniformLocation(outlineShader, "model");
   GLint outlineViewLoc = glGetUniformLocation(outlineShader, "view");
   GLint outlineProjectionLoc = glGetUniformLocation(outlineShader, "projection");

   // トゥーンシェーダのUniformLocation取得
   GLint toonModelLoc = glGetUniformLocation(toonShader, "model");
   GLint toonViewLoc = glGetUniformLocation(toonShader, "view");
   GLint toonProjectionLoc = glGetUniformLocation(toonShader, "projection");

   GLint objectColorLoc = glGetUniformLocation(toonShader, "objectColor");
   GLint lightColorLoc = glGetUniformLocation(toonShader, "lightColor");
   GLint lightPosLoc = glGetUniformLocation(toonShader, "lightPos");
   GLint viewPosLoc = glGetUniformLocation(toonShader, "viewPos");

   // 光源シェーダのUniformLocation取得
   GLint lightCubeModelLoc = glGetUniformLocation(lightCubeShader, "model");
   GLint lightCubeViewLoc = glGetUniformLocation(lightCubeShader, "view");
   GLint lightCubeProjectionLoc = glGetUniformLocation(lightCubeShader, "projection");

   // メインループ
   while (!glfwWindowShouldClose(window)) {
	  // フレーム時間
	  float currentFrame = static_cast<float>(glfwGetTime());
	  deltaTime = currentFrame - lastFrame;
	  lastFrame = currentFrame;

	  // 入力処理
	  processInput(window);

	  // 画面クリア
	  glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
	  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	  // projection設定 視野角
	  glm::mat4 projection = glm::mat4(1.0f);
	  projection = glm::perspective(glm::radians(fov), (float)windowedWidth / (float)windowedHeight, 0.1f, 100.0f);

	  // view設定 カメラ移動
	  glm::mat4 view = glm::mat4(1.0f);
	  view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);

	  // モデルの基本スケール
	  // 大きすぎる、小さすぎる場合に調整
	  float modelScale = 1.0f;

	  // アウトラインシェーダプログラムの使用
	  glUseProgram(outlineShader);
	  // 前面を捨てて、背面だけ描く
	  glCullFace(GL_FRONT);
	  // model設定
	  glm::mat4 outlineModel = glm::mat4(1.0f);
	  outlineModel = glm::scale(outlineModel, glm::vec3(modelScale * 1.05f));
	  glUniformMatrix4fv(outlineModelLoc, 1, GL_FALSE, glm::value_ptr(outlineModel));
	  glUniformMatrix4fv(outlineViewLoc, 1, GL_FALSE, glm::value_ptr(view));
	  glUniformMatrix4fv(outlineProjectionLoc, 1, GL_FALSE, glm::value_ptr(projection));
	  glBindVertexArray(modelVAO);
	  glDrawArrays(GL_TRIANGLES, 0, modelVertexCount);
	  // 通常描画に戻す
	  glCullFace(GL_BACK);

	  // トゥーンシェーダプログラムの使用
	  glUseProgram(toonShader);
	  glUniform3f(objectColorLoc, 0.31f, 0.52f, 0.0f);
	  glUniform3f(lightColorLoc, 1.0f, 1.0f, 1.0f);
	  // 光源の位置
	  lightPos.x = 2.0f * sin(static_cast<float>(glfwGetTime()));
	  lightPos.y = 0.0f;
	  lightPos.z = 1.5f * cos(static_cast<float>(glfwGetTime()));
	  glUniform3f(lightPosLoc, lightPos.x, lightPos.y, lightPos.z);
	  glUniform3f(viewPosLoc, cameraPos.x, cameraPos.y, cameraPos.z);
	  // model設定
	  glm::mat4 model = glm::mat4(1.0f);
	  model = glm::scale(model, glm::vec3(modelScale));
	  glUniformMatrix4fv(toonModelLoc, 1, GL_FALSE, glm::value_ptr(model));
	  glUniformMatrix4fv(toonViewLoc, 1, GL_FALSE, glm::value_ptr(view));
	  glUniformMatrix4fv(toonProjectionLoc, 1, GL_FALSE, glm::value_ptr(projection));
	  glBindVertexArray(modelVAO);
	  glDrawArrays(GL_TRIANGLES, 0, modelVertexCount);

	  // 光源キューブ描画ではカリングを一時的にOFF
	  glDisable(GL_CULL_FACE);
	  // 光源シェーダプログラムの使用
	  glUseProgram(lightCubeShader);
	  // model設定
	  glm::mat4 lightModel = glm::mat4(1.0f);
	  lightModel = glm::translate(lightModel, lightPos);
	  lightModel = glm::scale(lightModel, glm::vec3(0.15f));
	  glUniformMatrix4fv(lightCubeModelLoc, 1, GL_FALSE, glm::value_ptr(lightModel));
	  glUniformMatrix4fv(lightCubeViewLoc, 1, GL_FALSE, glm::value_ptr(view));
	  glUniformMatrix4fv(lightCubeProjectionLoc, 1, GL_FALSE, glm::value_ptr(projection));
	  glBindVertexArray(lightCubeVAO);
	  glDrawArrays(GL_TRIANGLES, 0, 36);
	  // 次のフレーム用に戻す
	  glEnable(GL_CULL_FACE);
	  glCullFace(GL_BACK);

	  // バッファの入れ替え
	  glfwSwapBuffers(window);
	  // マウスやキーボードなどのイベント処理
	  // これがないとウィンドウが応答しなくなる
	  glfwPollEvents();
   }

   // リソース解放
   glDeleteVertexArrays(1, &modelVAO);
   glDeleteBuffers(1, &modelVBO);

   glDeleteVertexArrays(1, &lightCubeVAO);
   glDeleteBuffers(1, &lightCubeVBO);

   glDeleteProgram(toonShader);
   glDeleteProgram(outlineShader);
   glDeleteProgram(lightCubeShader);

   // 作成したウィンドウを破棄
   glfwDestroyWindow(window);
   // GLFWライブラリを終了
   glfwTerminate();

   return 0;
}


// ウィンドウサイズが変更されたときのフレームコールバック関数
void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
   windowedWidth = width;
   windowedHeight = height;
   glViewport(0, 0, width, height);
}


// マウス操作関数
void mouse_callback(GLFWwindow* window, double xposIn, double yposIn) {
   float xpos = static_cast<float>(xposIn);
   float ypos = static_cast<float>(yposIn);

   // 視点を安定させる
   if (firstMouse) {
	  lastX = xpos;
	  lastY = ypos;
	  firstMouse = false;
   }

   float xoffset = xpos - lastX;
   float yoffset = lastY - ypos;
   lastX = xpos;
   lastY = ypos;
   
   // マウス感度
   float sensitivity = 0.1f;
   xoffset *= sensitivity;
   yoffset *= sensitivity;

   yaw += xoffset;
   pitch += yoffset;

   //上下視点の上限下限値設定
   if (pitch > 89.0f) {
	  pitch = 89.0f;
   }
   if (pitch < -89.0f) {
	  pitch = -89.0f;
   }

   // 方向ベクトル計算
   glm::vec3 direction;
   direction.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
   direction.y = sin(glm::radians(pitch));
   direction.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
   cameraFront = glm::normalize(direction);
}


// マウススクロールの拡大縮小関数
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
   fov -= (float)yoffset;
   if (fov < 1.0f) {
	  fov = 1.0f;
   }
   if (fov > 45.0f) {
	  fov = 45.0f;
   }
}


// 入力処理関数
void processInput(GLFWwindow* window) {
   // ESCでウィンドウ閉じる
   if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
	  glfwSetWindowShouldClose(window, true);
   }
   // Fでフルスクリーンと解除
   if (glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS && !fullscreenKeyPressed) {
	  toggleFullscreen(window);
	  fullscreenKeyPressed = true;
   }
   if (glfwGetKey(window, GLFW_KEY_F) == GLFW_RELEASE) {
	  fullscreenKeyPressed = false;
   }
   // WSADでの移動
   const float cameraSpeed = static_cast<float>(2.5 * deltaTime);
   if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {
	  cameraPos += cameraSpeed * cameraFront;
   }
   if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) {
	  cameraPos -= cameraSpeed * cameraFront;
   }
   if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) {
	  cameraPos -= glm::normalize(glm::cross(cameraFront, cameraUp)) * cameraSpeed;
   }
   if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) {
	  cameraPos += glm::normalize(glm::cross(cameraFront, cameraUp)) * cameraSpeed;
   }
}


// フルスクリーン化・解除関数
void toggleFullscreen(GLFWwindow* window) {
   isFullscreen = !isFullscreen;
   if (isFullscreen) {
	  // ウィンドウ状態の位置とサイズを保存
	  glfwGetWindowPos(window, &windowedX, &windowedY);
	  glfwGetWindowSize(window, &windowedWidth, &windowedHeight);

	  GLFWmonitor* monitor = glfwGetPrimaryMonitor();
	  const GLFWvidmode* mode = glfwGetVideoMode(monitor);

	  // フルスクリーン化
	  glfwSetWindowMonitor(window, monitor, 0, 0, mode->width, mode->height, mode->refreshRate);
	  glViewport(0, 0, mode->width, mode->height);
   }
   else {
	  // ウィンドウモードに戻す
	  glfwSetWindowMonitor(window, nullptr, windowedX, windowedY, SCR_WIDTH, SCR_HEIGHT, 0);
	  glViewport(0, 0, SCR_WIDTH, SCR_HEIGHT);
   }

   // 切り替え直後のマウスジャンプ防止
   firstMouse = true;
}


//シェーダファイルのオープン関数
std::string loadShaderSource(const std::string& path) {
   std::ifstream file(path);
   if (!file.is_open()) {
	  std::cerr << "Failed to open\n" << path << std::endl;
	  return "";
   }

   std::stringstream buffer;
   buffer << file.rdbuf();
   return buffer.str();
}


// シェーダープログラムの作成関数
GLuint createShaderProgram(const std::string& vertexPath, const std::string& fragmentPath) {
   // 頂点シェーダーのコンパイル
   std::string vertexCode = loadShaderSource(vertexPath);
   const GLchar* vertexSource = vertexCode.c_str();
   GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
   glShaderSource(vertexShader, 1, &vertexSource, nullptr);
   glCompileShader(vertexShader);

   // コンパイルエラーチェック
   GLint success;
   GLchar infoLog[512];
   glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
   if (!success) {
	  glGetShaderInfoLog(vertexShader, 512, nullptr, infoLog);
	  std::cerr << "ERROR::VERTEX_SHADER::COMPILATION_FAILED\n" << infoLog << std::endl;
	  glDeleteShader(vertexShader);
	  return 0;
   }

   // フラグメントシェーダーのコンパイル
   std::string fragmentCode = loadShaderSource(fragmentPath);
   const GLchar* fragmentSource = fragmentCode.c_str();
   GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
   glShaderSource(fragmentShader, 1, &fragmentSource, nullptr);
   glCompileShader(fragmentShader);

   // コンパイルエラーチェック
   glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
   if (!success) {
	  glGetShaderInfoLog(fragmentShader, 512, nullptr, infoLog);
	  std::cerr << "ERROR::FRAGMENT_SHADER::COMPILATION_FAILED\n" << infoLog << std::endl;
	  glDeleteShader(vertexShader);
	  glDeleteShader(fragmentShader);
	  return 0;
   }

   // シェーダープログラムのリンク
   GLuint shaderProgram = glCreateProgram();
   glAttachShader(shaderProgram, vertexShader);
   glAttachShader(shaderProgram, fragmentShader);
   glLinkProgram(shaderProgram);

   // リンクエラーチェック
   glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
   if (!success) {
	  glGetProgramInfoLog(shaderProgram, 512, nullptr, infoLog);
	  std::cerr << "ERROR::SHADER_PROGRAM::LINKING_FAILED\n" << infoLog << std::endl;
	  glDeleteShader(vertexShader);
	  glDeleteShader(fragmentShader);
	  glDeleteShader(shaderProgram);
	  return 0;
   }

   // シェーダーオブジェクトの削除
   glDeleteShader(vertexShader);
   glDeleteShader(fragmentShader);

   return shaderProgram;
}


// OBJの頂点文字列を分解する関数
OBJIndex parseOBJIndex(const std::string& token) {
   // 分解結果の保存場所 
   OBJIndex result;

   std::stringstream ss(token);
   std::string part;

   std::vector<std::string> parts;
   // '/'で区切られた所で分解
   while (std::getline(ss, part, '/')) {
	  parts.push_back(part);
   }
   // parts[0]の要素を頂点として読み込む
   if (parts.size() >= 1 && !parts[0].empty()) {
	  // 頂点側のインデックスへ
	  result.positionIndex = std::stoi(parts[0]) - 1;
   }
   // parts[2]の要素を法線として読み込む
   if (parts.size() >= 3 && !parts[2].empty()) {
	  // 法線側のインデックスへ
	  result.normalIndex = std::stoi(parts[2]) - 1;
   }

   return result;
}


// OBJファイルのオープン・頂点配列作成関数
bool loadOBJ(const std::string& path, std::vector<float>& outVertices) {
   std::ifstream file(path);

   if (!file.is_open()) {
	  std::cerr << "Failed to open OBJ file: " << path << std::endl;
	  return false;
   }

   // OBJの頂点・法線位置を一時保存する
   std::vector<glm::vec3> positions;
   std::vector<glm::vec3> normals;
   // 前回のデータをクリアにする
   outVertices.clear();

   std::string line;
   // OBJファイルの読み込み
   while (std::getline(file, line)) {
	  std::stringstream ss(line);
	  // 読み込んだ行の属性をv, vn, fをそれぞれ保存
	  std::string type;
	  ss >> type;
	  // "v" 頂点位置の読み込み
	  if (type == "v") {
		 glm::vec3 pos;
		 ss >> pos.x >> pos.y >> pos.z;
		 positions.push_back(pos);
	  }
	  // "vn" 法線位置の読み込み
	  else if (type == "vn") {
		 glm::vec3 normal;
		 ss >> normal.x >> normal.y >> normal.z;
		 normals.push_back(glm::normalize(normal));
	  }
	  // "f" 面情報の読み込み
	  else if (type == "f") {
		 // 一つの面を構成する頂点・法線の番号を保存
		 std::vector<OBJIndex> faceIndices;
		 std::string token;

		 while (ss >> token) {
			faceIndices.push_back(parseOBJIndex(token));
		 }

		 // 面を作れるか確認
		 if (faceIndices.size() < 3) {
			continue;
		 }

		 // 四角形以上でも三角形に分解する
		 // 先頭頂点を固定する扇状分割を使用している。
		 for (size_t i = 1; i + 1 < faceIndices.size(); ++i) {
			OBJIndex triangle[3] = {
				faceIndices[0],
				faceIndices[i],
				faceIndices[i + 1]
			};

			// 三角形の3頂点すべてに法線があるか確認
			bool hasAllNormals = triangle[0].normalIndex >= 0 && triangle[1].normalIndex >= 0 && triangle[2].normalIndex >= 0;
			
			// OBJに法線が無い場合に使用する面法線作成
			glm::vec3 faceNormal(0.0f);
			if (!hasAllNormals) {
			   glm::vec3 p0 = positions[triangle[0].positionIndex];
			   glm::vec3 p1 = positions[triangle[1].positionIndex];
			   glm::vec3 p2 = positions[triangle[2].positionIndex];
			   // 三角形の二辺を作成
			   glm::vec3 edge1 = p1 - p0;
			   glm::vec3 edge2 = p2 - p0;
			   // 二辺の外積より三角形の法線を得る
			   faceNormal = glm::normalize(glm::cross(edge1, edge2));
			}

			// 三角形の3頂点をOpenGL用の頂点配列へ展開する
			for (int j = 0; j < 3; ++j) {
			   int posIndex = triangle[j].positionIndex;

			   if (posIndex < 0 || posIndex >= static_cast<int>(positions.size())) {
				  std::cerr << "OBJ position index out of range." << std::endl;
				  return false;
			   }

			   glm::vec3 pos = positions[posIndex];

			   glm::vec3 normal;

			   if (hasAllNormals) {
				  int normalIndex = triangle[j].normalIndex;
				  // 法線が配列内にあるかチェック
				  if (normalIndex < 0 || normalIndex >= static_cast<int>(normals.size())) {
					 std::cerr << "OBJ normal index out of range." << std::endl;
					 return false;
				  }
				  // OBJの法線を使用する
				  normal = normals[normalIndex];
			   }
			   else {
				  // 法線がない場合は作成したものを使用
				  normal = faceNormal;
			   }

			   // 頂点位置を配列に追加
			   outVertices.push_back(pos.x);
			   outVertices.push_back(pos.y);
			   outVertices.push_back(pos.z);
			   // 法線位置を配列に追加
			   outVertices.push_back(normal.x);
			   outVertices.push_back(normal.y);
			   outVertices.push_back(normal.z);
			}
		 }
	  }
   }

   std::cout << "Loaded OBJ: " << path << std::endl;
   std::cout << "Vertex count: " << outVertices.size() / 6 << std::endl;

   return true;
}