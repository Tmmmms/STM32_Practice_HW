HW_2 Readme file

作业一：

文件：Task1_ButtonDebounce_ModeSwitch

作业二：

文件：Task2_BreathingLED_PWMServor

解释：

	TIM1频率为72MHz，PSC = 72 - 1, ARR = 20000 - 1;
	SG90舵机占空比2.5%~12.5%， 换算公式：
	$$
	CCR = \left(0.025 + (0.125 - 0.025)
	\times \frac{\theta}{180^\circ}\right)
	\times (ARR + 1)
	$$

作业三：

文件：Task3_ADCMeasure

作业四:

文件：Task4_LEDModeSwitch

作业五：

文件：Task5_ServorControl

解释：

	$$
	\theta = (180^\circ - 0^\circ)
	\times \frac{ADC_{Value}}{4095}
	$$
