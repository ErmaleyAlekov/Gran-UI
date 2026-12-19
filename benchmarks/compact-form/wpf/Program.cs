using System;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Threading;

class Program {
    static SolidColorBrush Color(string value) =>
        new SolidColorBrush((System.Windows.Media.Color)ColorConverter.ConvertFromString(value));

    [STAThread]
    static void Main() {
        var app = new Application();
        var form = new StackPanel { Width = 960, Height = 620, Background = Color("#202830") };
        var content = new StackPanel { Margin = new Thickness(24) };
        form.Children.Add(content);
        void Label(string title, int size) => content.Children.Add(new TextBlock {
            Text = title, FontSize = size, Foreground = Brushes.White, Margin = new Thickness(0,0,0,10)
        });
        Label("Activity monitor", 24);
        var bars = new Border[8];
        for (int i = 0; i < bars.Length; i++) {
            Label("Channel " + (i + 1), 16);
            bars[i] = new Border { Height = 12, Width = 8.8 * (i * 11 + 10),
                HorizontalAlignment = HorizontalAlignment.Left, Background = Color("#59b8ed") };
            content.Children.Add(new Border { Child = bars[i], Width = 880, Height = 12,
                HorizontalAlignment = HorizontalAlignment.Left, Background = Color("#354451"),
                Margin = new Thickness(0,0,0,10) });
        }
        int tick = 0;
        var timer = new DispatcherTimer { Interval = TimeSpan.FromMilliseconds(50) };
        timer.Tick += (_, _) => {
            tick = (tick + 1) % 101;
            for (int i = 0; i < bars.Length; i++) bars[i].Width = 8.8 * ((tick + i * 11 + 10) % 101);
        };
        var window = new Window { Content = form, Title = "WPF compact benchmark",
            SizeToContent = SizeToContent.WidthAndHeight };
        window.Loaded += (_, _) => timer.Start();
        app.Run(window);
    }
}
