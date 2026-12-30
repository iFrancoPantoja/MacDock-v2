#pragma once

namespace AutoStart {

// 查询当前用户是否已配置开机自启（优先校验 \MacDockAutoStart 计划任务，回退校验 HKCU Run 及 StartupApproved 状态）。
bool IsEnabled(bool forceRefresh = false);

// 开启或关闭开机自动启动，返回操作是否成功。
bool SetEnabled(bool enable);

// Verifica si la tarea programada \MacDockAutoStart está configurada con privilegios elevados (sin UAC).
bool IsElevatedEnabled(bool forceRefresh = false);

// Activa o desactiva el inicio automático como Administrador (TASK_RUNLEVEL_HIGHEST).
bool SetElevatedEnabled(bool enable);

// Handles internal elevated helper switches (--autostart-task-enable / --autostart-task-delete).
bool TryHandleHelperCommandLine(const wchar_t* cmdLine, int& outExitCode);

}  // namespace AutoStart
