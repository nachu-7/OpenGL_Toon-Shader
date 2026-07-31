#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

// カメラの移動方向を定義する列挙型
enum Camera_Movement {
   FORWARD,
   BACKWARD,
   LEFT,
   RIGHT
};

// カメラ・マウス操作の初期値
const float YAW = -90.0f;
const float PITCH = 0.0f;
const float CAMERA_SPEED = 2.5;
const float SENSITIVITY = 0.1f;
const float FOV = 45.0f;

class Camera {
public:
   // カメラの位置関係
   glm::vec3 CameraPosition;
   glm::vec3 CameraFront;
   glm::vec3 CameraUp;
   glm::vec3 CameraRight;
   glm::vec3 WorldUp;

   // カメラ・マウス操作関係
   float Yaw;
   float Pitch;
   float CameraSpeed;
   float MouseSensitivity;
   float Fov;

   // カメラの初期位置・位置変更　コンストラクタ
   Camera(
	  // カメラの初期位置
	  glm::vec3 position = glm::vec3(0.0f, 0.0f, 5.0f),
	  glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f),
	  float yaw = YAW,
	  float pitch = PITCH
   )
	  : CameraPosition(position),
	  CameraFront(glm::vec3(0.0f, 0.0f, -1.0f)),
	  WorldUp(up),
	  Yaw(yaw),
	  Pitch(pitch),
	  CameraSpeed(CAMERA_SPEED),
	  MouseSensitivity(SENSITIVITY),
	  Fov(FOV) {
	  updateCameraVectors();
   }
   // カメラの移動
   glm::mat4 GetViewMatrix() const {
	  return glm::lookAt(CameraPosition, CameraPosition + CameraFront, CameraUp);
   }

   // 入力処理関数
   void ProcessKeyboardInput(Camera_Movement direction, float deltaTime) {
	  // WSADでの移動
	  const float velocity = static_cast<float>(CameraSpeed * deltaTime);
	  if (direction == FORWARD) {
		 CameraPosition += CameraFront * velocity;
	  }
	  if (direction == BACKWARD) {
		 CameraPosition -= CameraFront * velocity;
	  }
	  if (direction == LEFT) {
		 CameraPosition -= CameraRight * velocity;
	  }
	  if (direction == RIGHT) {
		 CameraPosition += CameraRight * velocity;
	  }
   }


   void ProcessMouseMovement(float xoffset, float yoffset, GLboolean constrainPitch = true) {
	  // マウス感度
	  xoffset *= MouseSensitivity;
	  yoffset *= MouseSensitivity;

	  Yaw += xoffset;
	  Pitch += yoffset;

	  //上下視点の上限下限値設定
	  if (constrainPitch) {
		 if (Pitch > 89.0f) {
			Pitch = 89.0f;
		 }
		 if (Pitch < -89.0f) {
			Pitch = -89.0f;
		 }
	  }
	  updateCameraVectors();
   }


   // マウススクロールの拡大縮小関数
   void ProcessMouseScroll(float yoffset) {
	  Fov -= (float)yoffset;
	  if (Fov < 1.0f) {
		 Fov = 1.0f;
	  }
	  if (Fov > 45.0f) {
		 Fov = 45.0f;
	  }
   }


private:
   void updateCameraVectors() {
	  // 方向ベクトル計算
	  glm::vec3 direction;
	  direction.x = cos(glm::radians(Yaw)) * cos(glm::radians(Pitch));
	  direction.y = sin(glm::radians(Pitch));
	  direction.z = sin(glm::radians(Yaw)) * cos(glm::radians(Pitch));
	  CameraFront = glm::normalize(direction);
	  // カメラの方向を再度計算
	  CameraRight = glm::normalize(glm::cross(CameraFront, WorldUp));
	  CameraUp = glm::normalize(glm::cross(CameraRight, CameraFront));
   }

};