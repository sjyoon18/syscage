import subprocess
import sys
import re
import os


def run_syscage(arguments, pass_fds=()):
    return subprocess.run(
        ["./syscage", *arguments],
        capture_output=True,
        text=True,
        timeout=10,
        pass_fds=pass_fds
    )


def require(condition, message):
    if not condition:
        print(f"FAIL: {message}", file=sys.stderr)
        sys.exit(1)


def main():
    echo_result = run_syscage([
        "/bin/echo",
        "hello"
    ])

    require(
        echo_result.returncode == 0,
        "echo target did not exit with status 0"
    )
    require(
        "hello\n" in echo_result.stdout,
        "echo output was not observed"
    )

    exit_result = run_syscage([
        "/bin/sh",
        "-c",
        "exit 7"
    ])

    require(
        exit_result.returncode == 7,
        "target exit status 7 was not propagated"
    )

    missing_result = run_syscage([
        "not-a-real-program"
    ])

    require(
        missing_result.returncode == 127,
        "exec failure status 127 was not propagated"
    )
    require(
        "execvp:" in missing_result.stderr,
        "exec failure diagnostic was not observed"
    )

    privilege_result = run_syscage([
        "/bin/sh",
        "-c",
        'grep "^NoNewPrivs:" /proc/$$/status'
    ])

    require(
        privilege_result.returncode == 0,
        "no_new_privs inspection failed"
    )

    no_new_privs_enabled = re.search(
        r"^NoNewPrivs:\s+1$",
        privilege_result.stdout,
        re.MULTILINE
    )

    require(
        no_new_privs_enabled is not None,
        "target did not inherit no_new_privs"
    )

    memory_result = run_syscage([
        "./memory_probe"
    ])

    require(
        memory_result.returncode == 1,
        "oversized memory allocation was not rejected"
    )
    require(
        "Cannot allocate memory" in memory_result.stderr,
        "memory-limit failure diagnostic was not obeserved"
    )

    inherited_fd = os.open(
        "/etc/hosts",
        os.O_RDONLY
    )

    try:
        descriptor_result = run_syscage(
            [
                "/bin/sh",
                "-c",
                f"head -n 1 <&{inherited_fd}"
            ],
            pass_fds=(inherited_fd,)
        )
    finally:
        os.close(inherited_fd)

    require(
        descriptor_result.returncode == 2,
        "inherited descriptor remained usable"
    )
    require(
        "Bad file descriptor" in descriptor_result.stderr,
        "closed-descriptor diagnostic was not observed"
    )

    cpu_result = run_syscage([
        "/bin/sh",
        "-c",
        "while :; do :; done"
    ])

    require(
        cpu_result.returncode == 152,
        "CPU limit did not produce status 152"
    )
    require(
        "terminated by signal 24" in cpu_result.stderr,
        "SIGXCPU termination was not reported"
    )

    print("All SysCage integration tests passed.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
