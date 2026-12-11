/**********************************************************************************************************************
 * \file can_comm.h
 * \brief CAN 通信调度：通道 0 周期发送，通道 1 接收。
 *********************************************************************************************************************/
#ifndef CAN_COMM_H
#define CAN_COMM_H

#include "Ifx_Types.h"

#define CAN_COMM_TX_CHANNEL     (3u)
#define CAN_COMM_RX_CHANNEL     (3u)
#define CAN_COMM_ID             (0x123u)
#define CAN_COMM_TX_PERIOD_MS    (10u)
#define CAN_COMM_MSG_INTERVAL_MS (1u)
#define CAN_COMM_MSG_PER_TICK    (3u)
#define CAN_COMM_PAYLOAD_LEN     (8u)
#define CAN_COMM_MSG_COUNT       (30u)

boolean CanComm_Init(void);
void    CanComm_Task(void);

#endif /* CAN_COMM_H */
