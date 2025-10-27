#include "sch.h"

uint8_t currentTasks = 0;
uint32_t ERROR_CODE_G = 0;
Tasks taskList[SCH_MAX_TASKS];

void SCH_Init(void){
	deleteAllTasks();
	currentTasks = 0;
	ERROR_CODE_G = 0;
}

uint32_t SCH_Add_Task(void (*task)(), uint32_t delay, uint32_t period){
	if (currentTasks >= SCH_MAX_TASKS){
		ERROR_CODE_G = ERROR_SCH_TOO_MANY_TASKS;
		HAL_GPIO_TogglePin(led4_GPIO_Port, led4_Pin);
		return SCH_MAX_TASKS;
	}

	if (task == NULL){
		ERROR_CODE_G = ERROR_SCH_INVALID_INDEX;
		return SCH_MAX_TASKS;
	}

	if (delay > 0x7FFFFFFF){
		delay = 0;
	}

	taskList[currentTasks].funcPtr = task;
	taskList[currentTasks].delay = delay;
	taskList[currentTasks].period = period;
	taskList[currentTasks].runme = 0;
	taskList[currentTasks].taskID = currentTasks;
	taskList[currentTasks].isEmpty = false;
	taskList[currentTasks].isOneShot = (period == 0);

	currentTasks++;
	return currentTasks - 1;
}

void SCH_Update(void){
	for (int i = 0; i < currentTasks; i++){
		if (taskList[i].isEmpty) continue;

		if (taskList[i].delay > 0){
			taskList[i].delay--;
		}

		if (taskList[i].delay == 0){
			taskList[i].runme++;

			if (taskList[i].period > 0){
				taskList[i].delay = taskList[i].period;
			} else {
				taskList[i].delay = 0xFFFFFFFF;
			}
		}
	}
}

void SCH_Dispatch_Tasks(void){
	for (int i = 0; i < currentTasks; i++){
		if (taskList[i].isEmpty) continue;

		if (taskList[i].runme > 0){
			if (taskList[i].funcPtr != NULL){
				while (taskList[i].runme > 0){
					taskList[i].runme--;
					(*taskList[i].funcPtr)();

					if (taskList[i].isOneShot == true){
						SCH_Delete_Task(taskList[i].taskID);
						i--;
						break;
					}

					break;
				}
			} else {
				taskList[i].runme = 0;
				ERROR_CODE_G = ERROR_SCH_INVALID_INDEX;
			}
		}
	}
}

uint32_t SCH_Delete_Task(uint32_t taskID){
	if (taskID >= SCH_MAX_TASKS || taskID >= currentTasks){
		ERROR_CODE_G = ERROR_SCH_INVALID_INDEX;
		return ERROR_CODE_G;
	}

	if (taskList[taskID].isEmpty == true){
		ERROR_CODE_G = ERROR_SCH_INVALID_INDEX;
		return ERROR_CODE_G;
	}

	for (int i = taskID; i < currentTasks - 1; i++){
		taskList[i].funcPtr = taskList[i + 1].funcPtr;
		taskList[i].delay = taskList[i + 1].delay;
		taskList[i].period = taskList[i + 1].period;
		taskList[i].runme = taskList[i + 1].runme;
		taskList[i].taskID = i;
		taskList[i].isEmpty = taskList[i + 1].isEmpty;
		taskList[i].isOneShot = taskList[i + 1].isOneShot;
	}

	int lastIdx = currentTasks - 1;
	taskList[lastIdx].funcPtr = NULL;
	taskList[lastIdx].delay = 0;
	taskList[lastIdx].period = 0;
	taskList[lastIdx].runme = 0;
	taskList[lastIdx].taskID = 0;
	taskList[lastIdx].isEmpty = true;
	taskList[lastIdx].isOneShot = false;

	currentTasks--;
	ERROR_CODE_G = 0;
	return taskID;
}

void deleteAllTasks(void){
	for (int i = 0; i < SCH_MAX_TASKS; i++){
		taskList[i].funcPtr = NULL;
		taskList[i].delay = 0;
		taskList[i].period = 0;
		taskList[i].runme = 0;
		taskList[i].taskID = 0;
		taskList[i].isEmpty = true;
		taskList[i].isOneShot = false;
	}
	currentTasks = 0;
	ERROR_CODE_G = 0;
}
