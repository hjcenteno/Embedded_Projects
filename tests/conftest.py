"""
Prints the results. Each test gets one line, and any check that failed goes
right under it:

    test_c[display]    FAILED (16/17)
"""

import pytest

COLORS = {"PASSED": {"green": True}, "FAILED": {"red": True}}
STOPPED = {"red": True, "bold": True}


class Results:
    def __init__(self, terminal):
        self.terminal = terminal
        self.width = 0
        self.reports = {}

    def pytest_collection_finish(self, session):
        self.width = max((len(item.name) for item in session.items), default=0)

    def pytest_runtest_logreport(self, report):
        if report.when == "call" or report.failed:
            self.reports[report.nodeid] = report

    @pytest.hookimpl(trylast=True)
    def pytest_runtest_logfinish(self, nodeid):
        report = self.reports.pop(nodeid, None)
        if report is None:
            return

        info = dict(report.user_properties)
        word = info.get("stopped", report.outcome.upper())
        checks = f" ({info['checks']})" if "checks" in info else ""
        name = nodeid.split("::")[-1].ljust(self.width)

        self.terminal.ensure_newline()
        self.terminal.write(f"{name}  ")
        self.terminal.write_line(word + checks, **COLORS.get(word, STOPPED))

        details = report.longreprtext if report.failed else info.get("allowed", "")
        if details:
            self.terminal.write_line("")
            for line in details.strip("\n").splitlines():
                self.terminal.write_line(f"    {line}".rstrip())
            self.terminal.write_line("")


def pytest_report_teststatus(report):
    # keeps pytest's totals but hides the letters it prints while running
    if report.when == "call" and report.outcome in ("passed", "failed"):
        return report.outcome, "", ""
    return None


@pytest.hookimpl(trylast=True)
def pytest_configure(config):
    config.pluginmanager.register(Results(config.pluginmanager.get_plugin("terminalreporter")))
