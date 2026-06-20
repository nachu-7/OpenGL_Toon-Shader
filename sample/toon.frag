#version 460 core

in vec3 FragPos;
in vec3 Normal;

out vec4 FragColor;

uniform vec3 objectColor;
uniform vec3 lightColor;
uniform vec3 lightPos;
uniform vec3 viewPos;

void main() {
   // ambient 環境光
   // 最低限の全体色の強度
   float ambientStrength = 0.05;
   vec3 ambient = ambientStrength * lightColor;

   // diffuse 拡散光
   vec3 norm = normalize(Normal);
   vec3 lightDir = normalize(lightPos - FragPos);

   // 拡散反射の計算
   float diff = max(dot(norm, lightDir), 0.0);

   // トゥーンの段階
   float toon;
   if (diff > 0.95) {
      toon = 1.0;
      }
   else if(diff > 0.5) {
      toon = 0.55;
      }
   else if (diff > 0.25) {
      toon = 0.4;
      }
   else {
      toon = 0.2;
      }
   // トゥーンの拡散反射色
   vec3 diffuse = toon * lightColor;

   // specular 鏡面反射
   // 反射のハイライト強度
   float specularStrength = 0.35;
   vec3 viewDir = normalize(viewPos - FragPos);
   // 光の反射方向
   vec3 reflectDir = reflect(-lightDir, norm);
   // 鏡面反射成分
   float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32);

   // 二値化してトゥーン風にハイライト
   float specToon = step(0.5, spec);
   vec3 specular = specularStrength * specToon * lightColor;

   vec3 result = (ambient + diffuse + specular) * objectColor;

   FragColor = vec4(result, 1.0);
}