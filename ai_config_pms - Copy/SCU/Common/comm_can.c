/**********************************************************************************************************************
 * \file can_comm.c
 * \brief CAN 通信调度：CAN0 每 1 ms 发 3 帧，10 ms 轮完 30 种数据。
 *********************************************************************************************************************/
#include "comm_can.h"

#include "HAL/CAN/HalCan.h"
#include "Service/log.h"
#include "HAL/HalStm.h"

typedef struct
{
    uint32 id;
    uint8  len;
    uint8  data[CAN_COMM_PAYLOAD_LEN];
} CanComm_Msg;

/* 30 种数据：ID 0x100~0x11D，默认 8 字节。
 * 实际项目把 s_msgs[i].data 换成对应传感器/状态数据即可。 */
static CanComm_Msg s_msgs[CAN_COMM_MSG_COUNT] =
{
    { 0x100u, CAN_COMM_PAYLOAD_LEN, { 0u } },
    { 0x101u, CAN_COMM_PAYLOAD_LEN, { 0u } },
    { 0x102u, CAN_COMM_PAYLOAD_LEN, { 0u } },
    { 0x103u, CAN_COMM_PAYLOAD_LEN, { 0u } },
    { 0x104u, CAN_COMM_PAYLOAD_LEN, { 0u } },
    { 0x105u, CAN_COMM_PAYLOAD_LEN, { 0u } },
    { 0x106u, CAN_COMM_PAYLOAD_LEN, { 0u } },
    { 0x107u, CAN_COMM_PAYLOAD_LEN, { 0u } },
    { 0x108u, CAN_COMM_PAYLOAD_LEN, { 0u } },
    { 0x109u, CAN_COMM_PAYLOAD_LEN, { 0u } },
    { 0x10Au, CAN_COMM_PAYLOAD_LEN, { 0u } },
    { 0x10Bu, CAN_COMM_PAYLOAD_LEN, { 0u } },
    { 0x10Cu, CAN_COMM_PAYLOAD_LEN, { 0u } },
    { 0x10Du, CAN_COMM_PAYLOAD_LEN, { 0u } },
    { 0x10Eu, CAN_COMM_PAYLOAD_LEN, { 0u } },
    { 0x10Fu, CAN_COMM_PAYLOAD_LEN, { 0u } },
    { 0x110u, CAN_COMM_PAYLOAD_LEN, { 0u } },
    { 0x111u, CAN_COMM_PAYLOAD_LEN, { 0u } },
    { 0x112u, CAN_COMM_PAYLOAD_LEN, { 0u } },
    { 0x113u, CAN_COMM_PAYLOAD_LEN, { 0u } },
    { 0x114u, CAN_COMM_PAYLOAD_LEN, { 0u } },
    { 0x115u, CAN_COMM_PAYLOAD_LEN, { 0u } },
    { 0x116u, CAN_COMM_PAYLOAD_LEN, { 0u } },
    { 0x117u, CAN_COMM_PAYLOAD_LEN, { 0u } },
    { 0x118u, CAN_COMM_PAYLOAD_LEN, { 0u } },
    { 0x119u, CAN_COMM_PAYLOAD_LEN, { 0u } },
    { 0x11Au, CAN_COMM_PAYLOAD_LEN, { 0u } },
    { 0x11Bu, CAN_COMM_PAYLOAD_LEN, { 0u } },
    { 0x11Cu, CAN_COMM_PAYLOAD_LEN, { 0u } },
    { 0x11Du, CAN_COMM_PAYLOAD_LEN, { 0u } }
};

static boolean s_ready     = FALSE;
static uint32  s_counter   = 0u;
static uint32  s_nextMsgMs = 0u;
static uint8   s_msgIndex  = 0u;

boolean CanComm_Init(void)
{
    uint8 i;

    if (HalCan_Init(CAN_COMM_TX_CHANNEL) != TRUE)
    {
        return FALSE;
    }

    if(HalCan_Start(CAN_COMM_TX_CHANNEL) != TRUE)
    {
        return FALSE;
    }

#if (CAN_COMM_RX_CHANNEL != CAN_COMM_TX_CHANNEL)
    if (HalCan_Init(CAN_COMM_RX_CHANNEL) != TRUE)
    {
        return FALSE;
    }
#endif


    for (i = 0u; i < CAN_COMM_MSG_COUNT; i++)
    {
        uint8 j;
        for (j = 0u; j < s_msgs[i].len; j++)
        {
            s_msgs[i].data[j] = 0u;
        }
    }

    s_counter   = 0u;
    s_msgIndex  = 0u;
    s_nextMsgMs = HalStm_GetMs();
    s_ready     = TRUE;

    return TRUE;
}

void CanComm_Task(void)
{
    HalCan_Frame txFrame;
    HalCan_Frame rxFrame;
    CanComm_Msg *msg;
    uint32       now;
    uint8        i;
    uint8        k;

    if (s_ready == FALSE)
    {
        return;
    }

    now = HalStm_GetMs();

    /* 每 1 ms 发 3 帧，10 ms 轮完 30 种数据 */
    if ((sint32)(now - s_nextMsgMs) >= 0)
    {
        for (k = 0u; k < CAN_COMM_MSG_PER_TICK; k++)
        {
            msg = &s_msgs[s_msgIndex];

            msg->data[0] = (uint8)((s_counter >> 0) & 0xFFu);
            msg->data[1] = (uint8)((s_counter >> 8) & 0xFFu);
            for (i = 2u; i < msg->len; i++)
            {
                msg->data[i] = (uint8)((s_msgIndex * 0x10u) + i);
            }

            txFrame.id       = msg->id;
            txFrame.len      = msg->len;
            txFrame.extended = FALSE;
            txFrame.fd       = TRUE;
            txFrame.brs      = TRUE;

            for (i = 0u; i < msg->len; i++)
            {
                txFrame.data[i] = msg->data[i];
            }

            (void)HalCan_Send(CAN_COMM_TX_CHANNEL, &txFrame);

            s_msgIndex++;
            if (s_msgIndex >= CAN_COMM_MSG_COUNT)
            {
                s_msgIndex = 0u;
                s_counter++;
            }
        }

        s_nextMsgMs += CAN_COMM_MSG_INTERVAL_MS;
        if ((sint32)(now - s_nextMsgMs) > 0)
        {
            s_nextMsgMs = now + CAN_COMM_MSG_INTERVAL_MS;
        }
    }

    /* CAN3 接收 PC 报文，通过串口转发给上位机 */
    if (HalCan_Receive(CAN_COMM_RX_CHANNEL, &rxFrame) == TRUE)
    {
        LOG_I("CAN3", "rx id=0x%03X len=%u data=%02X %02X %02X %02X %02X %02X %02X %02X",
              (unsigned)rxFrame.id, (unsigned)rxFrame.len,
              (unsigned)rxFrame.data[0], (unsigned)rxFrame.data[1],
              (unsigned)rxFrame.data[2], (unsigned)rxFrame.data[3],
              (unsigned)rxFrame.data[4], (unsigned)rxFrame.data[5],
              (unsigned)rxFrame.data[6], (unsigned)rxFrame.data[7]);
    }

}
