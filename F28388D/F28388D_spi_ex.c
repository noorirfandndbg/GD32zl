//#############################################################################
// FILE:   test_ad5761r_reg_check.c
// TITLE:  AD5761R 寄存器读写通信检查程序
// BOARD:  TMS320F28388D (SPIA, CS=GPIO19)
//#############################################################################

#include "driverlib.h"
#include "device.h"
#include "board.h"

// ----------------------------------------------------------------------------
// [硬件引脚定义]
// ----------------------------------------------------------------------------
#define AD5761R_CS_PIN      19      // 片选 GPIO19
#define AD5761R_ALERT_PIN   40      // ALERT 引脚 (Input)
#define AD5761R_CLR_PIN     41      // CLEAR 引脚 (Output)

// ----------------------------------------------------------------------------
// [AD5761R 命令与参数]
// ----------------------------------------------------------------------------
// 关键：命令必须左移3位以对齐到 DB22-DB19 位
#define AD5761R_CMD(x)      ((uint8_t)((x) & 0x0F) << 3)

#define CMD_NOP             0X0//AD5761R_CMD(0x00) // 0x00
#define CMD_WR_UPDATE_DAC   0X3//AD5761R_CMD(0x03) // 0x18
#define CMD_WR_CTRL_REG     0X4//AD5761R_CMD(0x04) // 0x20
#define CMD_RD_CTRL_REG     0XC//AD5761R_CMD(0x0C) // 0x60 (读控制寄存器)
#define CMD_SW_FULL_RESET   0XF//AD5761R_CMD(0x0F) // 0x78

// 控制寄存器配置: ±10V量程(000), 开启内部基准(IRO=1), PV=0
// 二进制: 000 0 0010 0000 -> 0x0020
#define AD5761R_CTRL_CONFIG 0x0032

// ----------------------------------------------------------------------------
// 全局变量 (用于调试观察)
// ----------------------------------------------------------------------------
uint16_t u16ReadVal = 0;       // 读回的寄存器值
uint16_t u16CommStatus = 0;    // 通信状态: 0=未测试, 1=成功, 2=失败
uint16_t u16AlertStatus = 0;   // ALERT引脚状态

// ----------------------------------------------------------------------------
// 函数声明
// ----------------------------------------------------------------------------
void AD5761R_InitGPIO(void);
void AD5761R_InitSPI_ForceMode(void);
void AD5761R_Write(uint8_t cmd_byte, uint16_t data);
uint16_t AD5761R_Read(uint8_t cmd_byte);

// ----------------------------------------------------------------------------
// 主函数
// ----------------------------------------------------------------------------
void main(void)
{
    // 1. 系统初始化
    Device_init();
    Device_initGPIO();
    Interrupt_initModule();
    Interrupt_initVectorTable();

    // 2. Board 初始化 (SysConfig 生成的代码)
    Board_init();

    // 3. AD5761R 特定初始化
    // 强制修正 SPI 模式为 Mode 2 (POL1, PHA0) 且关闭 FIFO
    // AD5761R_InitSPI_ForceMode();
    AD5761R_InitGPIO();

    // 开启中断 (如果需要)
    EINT;
    ERTM;

    // --- 步骤 1: 软件复位 ---
    // 发送复位命令，确保芯片处于已知状态
    AD5761R_Write(CMD_SW_FULL_RESET, 0x0000);
    DEVICE_DELAY_US(5000); // 等待复位完成

    // --- 步骤 2: 写入控制寄存器 ---
    // 这一步至关重要，只有写入控制寄存器，芯片才会激活
    AD5761R_Write(CMD_WR_CTRL_REG, AD5761R_CTRL_CONFIG);
    DEVICE_DELAY_US(1000000);

    // [可选] 检查 ALERT 引脚
    // 如果配置成功且无错误，ALERT 应该为高电平 (取决于具体错误掩码配置)
    u16AlertStatus = GPIO_readPin(AD5761R_ALERT_PIN);
    if (u16AlertStatus == 1)
    {
        u16CommStatus = 1; // [成功] 读写完全匹配
    }
    else
    {
        u16CommStatus = 2; // [失败] 读回值不对 (常见 0xFFFF 或 0x0000)
        // 如果是 0xFFFF: 检查 SOMI 连线是否断开，或者命令是否移位
        // 如果是 0x0000: 检查 MOSI 连线，或芯片未上电
    }
    // --- 步骤 3: 读回验证 ---
    // 发送读取控制寄存器命令
    u16ReadVal = AD5761R_Read(CMD_RD_CTRL_REG);

    // --- 步骤 4: 结果判定 ---
    if (u16ReadVal == AD5761R_CTRL_CONFIG)
    {
        u16CommStatus = 1; // [成功] 读写完全匹配
    }
    else
    {
        u16CommStatus = 2; // [失败] 读回值不对 (常见 0xFFFF 或 0x0000)
        // 如果是 0xFFFF: 检查 SOMI 连线是否断开，或者命令是否移位
        // 如果是 0x0000: 检查 MOSI 连线，或芯片未上电
    }

    // 主循环
    while(1)
    {
      AD5761R_Write(CMD_WR_UPDATE_DAC, 0x8000);
      DEVICE_DELAY_US(1000);
      // // 测试成功后，可以在这里输出 DAC 电压波形
      // if(u16CommStatus == 1)
      // {
      //      // 示例: 输出 0V -> 0x8000 (对于 ±10V 双极性)
      //      AD5761R_Write(CMD_WR_UPDATE_DAC, 0x8000);
      //      DEVICE_DELAY_US(1000);
      // }
      // else
      // {
      //     // 失败重试逻辑 (方便调试时插拔杜邦线)
      //     DEVICE_DELAY_US(100000);
      //     AD5761R_Write(CMD_WR_CTRL_REG, AD5761R_CTRL_CONFIG);
      // }
    }
}

// ----------------------------------------------------------------------------
// 函数定义
// ----------------------------------------------------------------------------

// 初始化 AD5761R 专用 GPIO
void AD5761R_InitGPIO(void)
{
    // 配置 CS (GPIO19)
    GPIO_setPinConfig(GPIO_19_GPIO19);
    GPIO_setDirectionMode(AD5761R_CS_PIN, GPIO_DIR_MODE_OUT);
    GPIO_setPadConfig(AD5761R_CS_PIN, GPIO_PIN_TYPE_PULLUP);
    GPIO_writePin(AD5761R_CS_PIN, 1);

    // 配置 CLEAR (GPIO41) - 默认拉高
    GPIO_setPinConfig(GPIO_41_GPIO41);
    GPIO_setDirectionMode(AD5761R_CLR_PIN, GPIO_DIR_MODE_OUT);
    GPIO_writePin(AD5761R_CLR_PIN, 1);

    // 配置 ALERT (GPIO40) - 输入
    GPIO_setPinConfig(GPIO_40_GPIO40);
    GPIO_setDirectionMode(AD5761R_ALERT_PIN, GPIO_DIR_MODE_IN);
}

// 强制配置 SPI 参数 (覆盖 SysConfig 的部分设置)

// 写入 24 位数据 (命令8位 + 数据16位)
void AD5761R_Write(uint8_t cmd_byte, uint16_t data)
{
    // 拉低片选
    GPIO_writePin(AD5761R_CS_PIN, 0);

    // 1. 发送命令字节 (注意：传入前已移位)
    SPI_writeDataBlockingNonFIFO(mySPI0_BASE, (uint16_t)cmd_byte << 8);
    SPI_readDataBlockingNonFIFO(mySPI0_BASE);
    // 2. 发送数据高字节
    SPI_writeDataBlockingNonFIFO(mySPI0_BASE, data & 0xFF00);
    SPI_readDataBlockingNonFIFO(mySPI0_BASE);
    // 3. 发送数据低字节
    SPI_writeDataBlockingNonFIFO(mySPI0_BASE, (data & 0x00FF) << 8);
    SPI_readDataBlockingNonFIFO(mySPI0_BASE);
    // 等待传输完成
    while(SPI_isBusy(mySPI0_BASE));

    // 拉高片选
    GPIO_writePin(AD5761R_CS_PIN, 1);
}

// 读取寄存器值 (两帧操作)
uint16_t AD5761R_Read(uint8_t cmd_byte)
{
    uint16_t r2, r3;

    // --- 第一帧：发送读取请求 ---
    AD5761R_Write(cmd_byte, 0x0000);

    // 最小 SYNC 高电平时间延迟
    DEVICE_DELAY_US(2);

    // --- 第二帧：发送 NOP 移出数据 ---
    GPIO_writePin(AD5761R_CS_PIN, 0);

    // 发送 NOP (0x00)
    SPI_writeDataBlockingNonFIFO(mySPI0_BASE, (uint16_t)CMD_NOP << 8);
    SPI_readDataBlockingNonFIFO(mySPI0_BASE); // 忽略第一个返回字节

    // 发送 Dummy 1
    SPI_writeDataBlockingNonFIFO(mySPI0_BASE, 0x0000);
    r2 = SPI_readDataBlockingNonFIFO(mySPI0_BASE); // 高 8 位

    // 发送 Dummy 2
    SPI_writeDataBlockingNonFIFO(mySPI0_BASE, 0x0000);
    r3 = SPI_readDataBlockingNonFIFO(mySPI0_BASE); // 低 8 位

    while(SPI_isBusy(mySPI0_BASE));
    GPIO_writePin(AD5761R_CS_PIN, 1);

    // 拼接结果 (8-bit 模式下，接收数据在低 8 位)
    return ((r2 & 0xFF) << 8) | (r3 & 0xFF);
}
