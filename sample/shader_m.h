#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <iostream>
#include <string>
#include <fstream>
#include <sstream>
#include <unordered_map>

class Shader {
public:
   // シェーダファイルのオープン・作成　コンストラクタ
   Shader(const std::string& VertexPath, const std::string& FragmentPath) {
	  std::string vertexCode = loadShaderSource(VertexPath);
	  std::string fragmentCode = loadShaderSource(FragmentPath);
	  if (vertexCode.empty() || fragmentCode.empty()) {
		 std::cerr << "Failed to load shader files" << std::endl;
		 return;
	  }
	  // 頂点シェーダコンパイルチェック
	  const int vertexShader = compileShader(GL_VERTEX_SHADER, vertexCode, VertexPath);
	  if (!vertexShader) {
		 return;
	  }
	  // フラグメントシェーダコンパイルチェック
	  const int fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragmentCode, FragmentPath);
	  if (!fragmentShader) {
		 glDeleteShader(vertexShader);
		 return;
	  }
	  // シェーダプログラムのリンク
	  programID = glCreateProgram();
	  glAttachShader(programID, vertexShader);
	  glAttachShader(programID, fragmentShader);
	  glLinkProgram(programID);
	  // リンクエラーチェック
	  int success = false;
	  glGetProgramiv(programID, GL_LINK_STATUS, &success);
	  if (success != true) {
		 char infoLog[512]{};
		 glGetProgramInfoLog(programID, 512, nullptr, infoLog);
		 std::cerr << "ERROR::SHADER_PROGRAM::LINKING_FAILED\n" << infoLog << std::endl;
		 glDeleteProgram(programID);
		 programID = 0;
	  }
	  // シェーダオブジェクトの削除
	  glDeleteShader(vertexShader);
	  glDeleteShader(fragmentShader);
   }
   
   //シェーダファイル削除　デストラクタ
   ~Shader() {
	  if (programID != 0) {
		 glDeleteProgram(programID);
	  }
   }

   // シェーダファイル使用
   void use() const {
	  glUseProgram(programID);
   }
   // シェーダファイル確認
   bool isValid() const {
	  return programID != 0;
   }
   // Uniformセット関数
   void setBool(const std::string& name, bool value) const {
	  const int location = getUniformLocation(name);
	  if (location == -1) {
		 return;
	  }
	  glUniform1i(location, (int)value);
   }
   void setInt(const std::string& name, int value) const {
	  const int location = getUniformLocation(name);
	  if (location == -1) {
		 return;
	  }
	  glUniform1i(location, value);
   }
   void setFloat(const std::string& name, float value) const {
	  const int location = getUniformLocation(name);
	  if (location == -1) {
		 return;
	  }
	  glUniform1f(location, value);
   }
   void setVec2(const std::string& name, const glm::vec2& value) const {
	  const int location = getUniformLocation(name);
	  if (location == -1) {
		 return;
	  }
	  glUniform2fv(location, 1, glm::value_ptr(value));
   }
   void setVec3(const std::string& name, const glm::vec3& value) const {
	  const int location = getUniformLocation(name);
	  if (location == -1) {
		 return;
	  }
	  glUniform3fv(location, 1, glm::value_ptr(value));
   }
   void setVec4(const std::string& name, const glm::vec4& value) const {
	  const int location = getUniformLocation(name);
	  if (location == -1) {
		 return;
	  }
	  glUniform4fv(location, 1, glm::value_ptr(value));
   }
   void setMat2(const std::string& name, const glm::mat2& mat) const {
	  const int location = getUniformLocation(name);
	  if (location == -1) {
		 return;
	  }
	  glUniformMatrix2fv(location, 1, GL_FALSE, glm::value_ptr(mat));
   }
   void setMat3(const std::string& name, const glm::mat3& mat) const {
	  const int location = getUniformLocation(name);
	  if (location == -1) {
		 return;
	  }
	  glUniformMatrix3fv(location, 1, GL_FALSE, glm::value_ptr(mat));
   }
   void setMat4(const std::string& name, const glm::mat4& mat) const {
	  const int location = getUniformLocation(name);
	  if (location == -1) {
		 return;
	  }
	  glUniformMatrix4fv(location, 1, GL_FALSE, glm::value_ptr(mat));
   }

private:
   // シェーダをIDとして管理
   unsigned int programID = 0;
   // Uniformをキャッシュとして保存
   mutable std::unordered_map<std::string, int> uniformLocationCache;

   // シェーダファイルのオープン関数
   static std::string loadShaderSource(const std::string& path) {
	  std::ifstream file(path);
	  if (!file.is_open()) {
		 std::cerr << "Failed to open shader file:" << path << std::endl;
		 return "";
	  }
	  std::stringstream buffer;
	  buffer << file.rdbuf();
	  return buffer.str();
   }

   // シェーダのプログラムコンパイル
   static unsigned int compileShader(unsigned int type, const std::string& source, const std::string& sourcePath) {
	  const char* src = source.c_str();
	  unsigned int shader = glCreateShader(type);
	  glShaderSource(shader, 1, &src, nullptr);
	  glCompileShader(shader);
	  int success = false;
	  glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
	  if (!success) {
		 char infoLog[512];
		 glGetShaderInfoLog(shader, 512, nullptr, infoLog);
		 std::cerr << "Shader compilation failed:" << sourcePath << '\n' << infoLog << std::endl;
		 glDeleteShader(shader);
		 return 0;
	  }
	  return shader;
   }

   int getUniformLocation(const std::string& name) const {
	  // 取得済みなら保存値を返す
	  const auto iterator = uniformLocationCache.find(name);
	  if (iterator != uniformLocationCache.end()) {
		 return iterator->second;
	  }

	  // 初回のみ問い合わせ
	  const int location = glGetUniformLocation(programID, name.c_str());
	  uniformLocationCache.emplace(name, location);
	  if (location == -1) {
		 std::cerr << "Uniform not found:" << name << std::endl;
	  }

	  return location;
   }
};