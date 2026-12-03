 # AI 使用说明

模型为 deep seekV4-flash


## 0. MCU的选择
文件喂给AI，并且说明相关预算，挑选了一颗适合的MCU



 ## 1. .gitignore的书写
 见 [.gitignore](.gitignore)

 ## 2. 代码部分
 AI讲解整体结构框架的学习顺序，整个工程的实现顺序

 整个工程的大体结构

 AI讲解相关的一些专有算法，例如：插补算法，梯形曲线，S型曲线

 生成相关代码（插补算法，梯形曲线，S型曲线），根据其代码进行自己的理解能力进行相应的改造

 相关的学习，设置各种状态位以及bool类型的应用


 printf 重定向串口1

书写代码的过程中，初版bsp_pwm,app_t2,app_t3,三个文件中间只有调取相关函数时候有所交集，并且逻辑通道与物理通道的映射之间存在差别，例如t3中的char3对应t2中的char2，易造成错误理解与问题，AI直接利用一个数组将三者串联起来
```c
//各关节零点角度（0.1度）：上电、回零、T2初始位置都引用这张表
const int16_t servo_zero_angle[SERVO_JOINT_COUNT] = {
    [SERVO_BASE]     = 0,   //1500us：连续旋转舵机的停止点
    [SERVO_SHOULDER] = 1400,
    [SERVO_ELBOW]    = 1200,
    [SERVO_CLAW]     = 300,
};
```



 ## 3. 文件的链接
 新写完的app_xx,bsp_xx 将其引入[CMakeLists.txt](CMakeLists.txt)

 ## 4. MD部分
AI教学相关的书写格式，文件的链接，将pdf与图片插入格式写出


书写插补算法的说明与参数 [插补算法.MD](插补算法.MD)

## 5. 最后的检查
 在编译运行失败后让AI检查一遍

 ## 6. vscode自带的代码补全

 ## 7. 设计原理图的制作
 通过我给的思路，以及实现形式进行制作（部分内容未能实现）

 ## 8.最后的检查
 注释是或否错误。代码是否可行

 


<div align="center">
  <h3>🐳 DeepSeek 联合开发认证</h3>
  <p>
    <b>[ 人类（我） ]</b> 💡 提供灵感、烧板子、扫断齿轮 <br>
    <b>[ AI（DeepSeek）]</b> 💻 输出 CMake、写 S 曲线、解释 LDO <br>
    <i>"代码是你写的，Bug 也是你调的" —— 赛博包工头 🐳</i>
  </p>
</div>