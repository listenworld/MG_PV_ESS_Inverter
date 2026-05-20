#ifndef _DSP_MATH_H_
#define _DSP_MATH_H_



/*
*
*arm_cos_f32(Angle_Arc);									传入弧度制，输出cos
*arm_sin_f32(Angle_Arc);									传入弧度制，输出sin
*arm_sin_cos_f32(Angle,&Sin,&Cos);				传入角度，		输出sin，cos
*
*arm_sqrt_f32(Input,&Output);							传入一个32位浮点数，输出平方根
*
* arm_std_f32(Array, 3, &Std);						传入数组、长度，输出标准差
* arm_rms_f32(Array, 3, &Rms);						传入数组、长度，输出均方根
* arm_var_f32(Array, 3, &Var);						传入数组、长度，输出方差
*
* arm_copy_f32(Array_A, Array_B, 3);			将Array_A的前3个元素拷贝到Array_B
* arm_fill_f32(5.0f, Array_B, 3);					将Array_B的前3个元素填充为5.0f
*
* arm_add_f32(Array_A, Array_B, Result_Array, 3);				求和：Result_Array[n] = Array_A[n] + Array_B[n]
* arm_sub_f32(Array_A, Array_B, Result_Array, 3);				求差：Result_Array[n] = Array_A[n] - Array_B[n]
* arm_abs_f32(Array_B, Result_Array, 3);								求绝对值：Result_Array[n] = |Array_B[n]|
* arm_mult_f32(Array_A, Array_B, Result_Array, 3);			求乘积：Result_Array[n] = Array_A[n] * Array_B[n]
*
* arm_dot_prod_f32(Array_A, Array_B, 3, &Dot_result);		点乘：Dot_result = Array_A[0]*Array_B[0] + ... + Array_A[2]*Array_B[2]
* arm_negate_f32(Array_A, Result_Array, 3);							求相反数：Result_Array[n] = -Array_A[n]
* arm_scale_f32(Array_A, 1.5f, Result_Array, 3);				比例缩放：Result_Array[n] = Array_A[n] * 1.5f
*/
#endif 

