# 修复 PlatformIO/SCons 在 Windows 上调用 cmd.exe 时当前工作目录丢失的问题。
# 仅 Windows 生效；Linux/macOS 没有这个问题。
import subprocess
import sys

Import("env")

if sys.platform == "win32":
    _project_dir = env.subst("$PROJECT_DIR")

    def _spawn_with_cwd(sh, escape, cmd, args, env):
        command_line = " ".join(args)
        wrapped = f'cd /d "{_project_dir}" && {command_line}'
        return subprocess.call(wrapped, shell=True, env=env)

    env['SPAWN'] = _spawn_with_cwd
