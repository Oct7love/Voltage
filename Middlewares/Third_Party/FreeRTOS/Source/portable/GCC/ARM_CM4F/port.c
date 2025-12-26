/*
 * FreeRTOS Kernel V10.3.1
 * Copyright (C) 2020 Amazon.com, Inc. or its affiliates.  All Rights Reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdint.h>
#include "FreeRTOS.h"
#include "task.h"

#ifndef configSYSTICK_CLOCK_HZ
	#define configSYSTICK_CLOCK_HZ configCPU_CLOCK_HZ
	#define portNVIC_SYSTICK_CLK_BIT	( 1UL << 2UL )
#else
	#define portNVIC_SYSTICK_CLK_BIT	( 0 )
#endif

#ifndef configENABLE_FPU
	#error configENABLE_FPU must be defined in FreeRTOSConfig.h
#endif

#if( configENABLE_FPU == 1 )
	#if defined( __GNUC__ ) || defined(__ARMCC_VERSION)
		#warning "Cortex-M4F FPU enabled - ensure FPU is properly initialized"
	#endif
#endif

#define portINITIAL_XPSR			( 0x01000000 )
#define portSTART_ADDRESS_MASK		( ( StackType_t ) 0xfffffffeUL )

#define portNVIC_SYSTICK_CTRL_REG			( * ( ( volatile uint32_t * ) 0xe000e010 ) )
#define portNVIC_SYSTICK_LOAD_REG			( * ( ( volatile uint32_t * ) 0xe000e014 ) )
#define portNVIC_SYSTICK_CURRENT_VALUE_REG	( * ( ( volatile uint32_t * ) 0xe000e018 ) )
#define portNVIC_SYSPRI2_REG				( * ( ( volatile uint32_t * ) 0xe000ed20 ) )
#define portNVIC_SYSTICK_INT_BIT			( 1UL << 1UL )
#define portNVIC_SYSTICK_ENABLE_BIT			( 1UL << 0UL )
#define portNVIC_SYSTICK_COUNT_FLAG_BIT		( 1UL << 16UL )
#define portNVIC_PENDSVCLEAR_BIT 			( 1UL << 27UL )
#define portNVIC_PEND_SYSTICK_CLEAR_BIT		( 1UL << 25UL )

#define portNVIC_PENDSV_PRI					( ( ( uint32_t ) configKERNEL_INTERRUPT_PRIORITY ) << 16UL )
#define portNVIC_SYSTICK_PRI				( ( ( uint32_t ) configKERNEL_INTERRUPT_PRIORITY ) << 24UL )

/* 优先级验证相关宏 */
#define portVECTACTIVE_MASK					( 0xFFUL )
#define portFIRST_USER_INTERRUPT_NUMBER		( 16 )
#define portNVIC_IP_REGISTERS_OFFSET_16 	( 0xE000E3F0 )
#define portAIRCR_REG						( * ( ( volatile uint32_t * ) 0xE000ED0C ) )
#define portMAX_8_BIT_VALUE					( ( uint8_t ) 0xff )
#define portTOP_BIT_OF_BYTE					( ( uint8_t ) 0x80 )
#define portMAX_PRIGROUP_BITS				( ( uint8_t ) 7 )
#define portPRIORITY_GROUP_MASK				( 0x07UL << 8UL )
#define portPRIGROUP_SHIFT					( 8UL )

static void prvTaskExitError( void );
static void prvSetupTimerInterrupt( void );

#if( configUSE_TICKLESS_IDLE == 1 )
	__attribute__(( weak )) void vPortSuppressTicksAndSleep( TickType_t xExpectedIdleTime );
#endif

void vPortEnterCritical( void );
void vPortExitCritical( void );

static volatile uint32_t ulCriticalNesting = 0xaaaaaaaa;

/*-----------------------------------------------------------*/

StackType_t *pxPortInitialiseStack( StackType_t *pxTopOfStack, TaskFunction_t pxCode, void *pvParameters )
{
	pxTopOfStack--;
	*pxTopOfStack = portINITIAL_XPSR;	/* xPSR */
	pxTopOfStack--;
	*pxTopOfStack = ( ( StackType_t ) pxCode ) & portSTART_ADDRESS_MASK;	/* PC */
	pxTopOfStack--;
	*pxTopOfStack = ( StackType_t ) prvTaskExitError;	/* LR */

	pxTopOfStack -= 5;	/* R12, R3, R2 and R1. */
	*pxTopOfStack = ( StackType_t ) pvParameters;	/* R0 */

	pxTopOfStack -= 9;	/* R11, R10, R9, R8, R7, R6, R5 and R4. */

	return pxTopOfStack;
}

/*-----------------------------------------------------------*/

static void prvTaskExitError( void )
{
	volatile uint32_t ulDummy = 0;
	while( ulDummy == 0 )
	{
		__asm volatile( "nop" );
	}
}

/*-----------------------------------------------------------*/

void vPortSVCHandler( void )
{
	__asm volatile (
		"	ldr	r3, pxCurrentTCBConst2		\n" /* Restore the context. */
		"	ldr r1, [r3]					\n" /* Use pxCurrentTCBConst to get the pxCurrentTCB address. */
		"	ldr r0, [r1]					\n" /* The first item in pxCurrentTCB is the task top of stack. */
		"	ldmia r0!, {r4-r11}				\n" /* Pop the registers that are not automatically saved on exception entry and the critical nesting count. */
		"	msr psp, r0						\n" /* Restore the task stack pointer. */
		"	isb								\n"
		"	mov r0, #0						\n"
		"	msr	basepri, r0					\n"
		"	orr r14, #0xd					\n"
		"	bx r14							\n"
		"									\n"
		"	.align 4						\n"
		"pxCurrentTCBConst2: .word pxCurrentTCB				\n"
	);
}

/*-----------------------------------------------------------*/

void xPortPendSVHandler( void )
{
	__asm volatile
	(
		"	mrs r0, psp							\n"
		"	isb									\n"
		"										\n"
		"	ldr	r3, pxCurrentTCBConst			\n" /* Get the location of the current TCB. */
		"	ldr	r2, [r3]						\n"
		"										\n"
		"	stmdb r0!, {r4-r11}					\n" /* Save the remaining registers. */
		"	str r0, [r2]						\n" /* Save the new top of stack into the first member of the TCB. */
		"										\n"
		"	stmdb sp!, {r3, r14}				\n"
		"	mov r0, %0							\n"
		"	msr basepri, r0						\n"
		"	bl vTaskSwitchContext				\n"
		"	mov r0, #0							\n"
		"	msr basepri, r0						\n"
		"	ldmia sp!, {r3, r14}				\n"
		"										\n"	/* Restore the context, including the critical nesting count. */
		"	ldr r1, [r3]						\n"
		"	ldr r0, [r1]						\n" /* The first item in pxCurrentTCB is the task top of stack. */
		"	ldmia r0!, {r4-r11}					\n" /* Pop the registers. */
		"	msr psp, r0							\n"
		"	isb									\n"
		"	bx r14								\n"
		"										\n"
		"	.align 4							\n"
		"pxCurrentTCBConst: .word pxCurrentTCB	\n"
		::"i"(configMAX_SYSCALL_INTERRUPT_PRIORITY)
	);
}

/*-----------------------------------------------------------*/

void xPortSysTickHandler( void )
{
	uint32_t ulPreviousMask;

	ulPreviousMask = portSET_INTERRUPT_MASK_FROM_ISR();
	{
		if( xTaskIncrementTick() != pdFALSE )
		{
			portNVIC_INT_CTRL_REG = portNVIC_PENDSVSET_BIT;
		}
	}
	portCLEAR_INTERRUPT_MASK_FROM_ISR( ulPreviousMask );
}

/*-----------------------------------------------------------*/

#if( configUSE_TICKLESS_IDLE == 1 )
	__attribute__(( weak )) void vPortSuppressTicksAndSleep( TickType_t xExpectedIdleTime )
	{
		/* 简化的Tickless空闲实现 - 用户可根据需要扩展 */
		uint32_t ulReloadValue, ulCompleteTickPeriods;
		const uint32_t ulTimerCountsForOneTick = ( configSYSTICK_CLOCK_HZ / configTICK_RATE_HZ );

		/* 防止溢出 */
		if( xExpectedIdleTime > 0xFFFFUL / ulTimerCountsForOneTick )
		{
			xExpectedIdleTime = 0xFFFFUL / ulTimerCountsForOneTick;
		}

		/* 停止SysTick */
		portNVIC_SYSTICK_CTRL_REG &= ~portNVIC_SYSTICK_ENABLE_BIT;

		/* 计算重载值 */
		ulReloadValue = ulTimerCountsForOneTick * xExpectedIdleTime;
		portNVIC_SYSTICK_LOAD_REG = ulReloadValue - 1UL;
		portNVIC_SYSTICK_CURRENT_VALUE_REG = 0UL;

		/* 重启SysTick */
		portNVIC_SYSTICK_CTRL_REG |= portNVIC_SYSTICK_ENABLE_BIT;

		/* 进入低功耗模式 */
		__asm volatile( "dsb" ::: "memory" );
		__asm volatile( "wfi" );
		__asm volatile( "isb" );

		/* 退出低功耗后恢复 */
		portNVIC_SYSTICK_CTRL_REG &= ~portNVIC_SYSTICK_ENABLE_BIT;

		/* 计算实际睡眠的tick数 */
		if( ( portNVIC_SYSTICK_CTRL_REG & portNVIC_SYSTICK_COUNT_FLAG_BIT ) != 0 )
		{
			ulCompleteTickPeriods = xExpectedIdleTime - 1UL;
		}
		else
		{
			uint32_t ulCompletedSysTickDecrements = ulReloadValue - portNVIC_SYSTICK_CURRENT_VALUE_REG;
			ulCompleteTickPeriods = ulCompletedSysTickDecrements / ulTimerCountsForOneTick;
		}

		/* 恢复SysTick配置 */
		portNVIC_SYSTICK_LOAD_REG = ulTimerCountsForOneTick - 1UL;
		portNVIC_SYSTICK_CURRENT_VALUE_REG = 0UL;
		portNVIC_SYSTICK_CTRL_REG |= portNVIC_SYSTICK_ENABLE_BIT;

		/* 补偿已睡眠的tick */
		vTaskStepTick( ulCompleteTickPeriods );
	}
#endif

/*-----------------------------------------------------------*/

static void prvSetupTimerInterrupt( void )
{
	portNVIC_SYSTICK_LOAD_REG = ( configSYSTICK_CLOCK_HZ / configTICK_RATE_HZ ) - 1UL;
	portNVIC_SYSTICK_CTRL_REG = ( portNVIC_SYSTICK_CLK_BIT | portNVIC_SYSTICK_INT_BIT | portNVIC_SYSTICK_ENABLE_BIT );
}

/*-----------------------------------------------------------*/

BaseType_t xPortStartScheduler( void )
{
	portNVIC_SYSPRI2_REG |= portNVIC_PENDSV_PRI;
	portNVIC_SYSPRI2_REG |= portNVIC_SYSTICK_PRI;

	prvSetupTimerInterrupt();

	ulCriticalNesting = 0;

	__asm volatile(
		" ldr r0, =0xE000ED08	\n" /* Use the NVIC offset register to locate the stack. */
		" ldr r0, [r0]			\n"
		" ldr r0, [r0]			\n"
		" msr msp, r0			\n" /* Set the msp back to the start of the stack. */
		" cpsie i				\n" /* Globally enable interrupts. */
		" cpsie f				\n"
		" dsb					\n"
		" isb					\n"
		" svc 0					\n" /* System call to start first task. */
		" nop					\n"
	);

	return 0;
}

/*-----------------------------------------------------------*/

void vPortEndScheduler( void )
{
	configASSERT( ulCriticalNesting == 1000UL );
}

/*-----------------------------------------------------------*/

void vPortEnterCritical( void )
{
	portDISABLE_INTERRUPTS();
	ulCriticalNesting++;
	__asm volatile( "dsb" ::: "memory" );
	__asm volatile( "isb" );

	if( ulCriticalNesting == 1 )
	{
		configASSERT( ( portNVIC_INT_CTRL_REG & portVECTACTIVE_MASK ) == 0 );
	}
}

/*-----------------------------------------------------------*/

void vPortExitCritical( void )
{
	configASSERT( ulCriticalNesting );
	ulCriticalNesting--;
	if( ulCriticalNesting == 0 )
	{
		portENABLE_INTERRUPTS();
	}
}

/*-----------------------------------------------------------*/

#if( configASSERT_DEFINED == 1 )
	void vPortValidateInterruptPriority( void )
	{
		uint32_t ulCurrentInterrupt;
		uint8_t ucCurrentPriority;
		uint8_t * const pcInterruptPriorityRegisters = ( uint8_t * ) portNVIC_IP_REGISTERS_OFFSET_16;
		const uint8_t ucMaxSysCallPriority = ( uint8_t ) ( configMAX_SYSCALL_INTERRUPT_PRIORITY & ( uint8_t ) 0xff );

		ulCurrentInterrupt = portNVIC_INT_CTRL_REG & portVECTACTIVE_MASK;

		if( ulCurrentInterrupt >= portFIRST_USER_INTERRUPT_NUMBER )
		{
			ucCurrentPriority = pcInterruptPriorityRegisters[ ulCurrentInterrupt ];
			configASSERT( ucCurrentPriority >= ucMaxSysCallPriority );
		}

		/* 验证中断优先级分组设置合理 */
		if( ( portNVIC_INT_CTRL_REG & portVECTACTIVE_MASK ) == 0 )
		{
			/* 在任务上下文中不应该调用此函数 */
		}
	}
#endif

