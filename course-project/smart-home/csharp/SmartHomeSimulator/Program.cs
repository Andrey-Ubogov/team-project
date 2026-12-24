#nullable enable
using System;
using System.Linq;
using System.Text;
using SmartHomeSimulator;

Console.InputEncoding = Encoding.UTF8;
Console.OutputEncoding = Encoding.UTF8;

bool demoMode = args.Any(a => string.Equals(a, "--demo", StringComparison.OrdinalIgnoreCase));
var app = new SimulatorApp(!demoMode);
if (demoMode)
{
    app.RunFullDemo();
}
else
{
    app.RunInteractive();
}
