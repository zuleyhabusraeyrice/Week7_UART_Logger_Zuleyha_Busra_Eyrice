namespace Week7Telemetry
{
    public partial class Form1 : Form
    {
        private readonly System.IO.Ports.SerialPort _port = new("COM9", 115200);

        private readonly System.Windows.Forms.Timer _okumaZamanlayicisi =
            new() { Interval = 100 };
        private readonly Label _sicaklik = new() { AutoSize = true, Text = "Sýcaklýk: —" };
        private readonly Label _pot = new() { AutoSize = true, Text = "Pot: —" };
        private readonly Label _isik = new() { AutoSize = true, Text = "Iþýk: —" };
        private readonly Label _buton = new() { AutoSize = true, Text = "Buton: —" };
        private readonly Label _ax = new() { AutoSize = true, Text = "X: —" };
        private readonly Label _ay = new() { AutoSize = true, Text = "Y: —" };
        private readonly Label _az = new() { AutoSize = true, Text = "Z: —" };
        private readonly ComboBox _portListesi = new()
        {
            DropDownStyle = ComboBoxStyle.DropDownList,
            Width = 100
        };

        private readonly Button _yenile = new() { Text = "Yenile", Width = 80 };
        private readonly Panel _grafik = new() { BackColor = Color.White };
        private readonly Queue<(int Pot, int Isik)> _olcumler = new();
        private string _yarimSatir = "";

        public Form1()
        {
            InitializeComponent();
            btnConnect.Text = "Baðlan";
            btnConnect.Width = 150;

            _sicaklik.Location = new Point(btnConnect.Right + 20, btnConnect.Top + 6);
            _pot.Location = new Point(_sicaklik.Left + 160, _sicaklik.Top);

            Controls.Add(_sicaklik);
            Controls.Add(_pot);
            _isik.Location = new Point(_pot.Left + 110, _pot.Top);
            _buton.Location = new Point(_isik.Left + 110, _isik.Top);

            Controls.Add(_isik);
            Controls.Add(_buton);
            _ax.Location = new Point(btnConnect.Left, btnConnect.Bottom + 8);
            _ay.Location = new Point(_ax.Left + 130, _ax.Top);
            _az.Location = new Point(_ay.Left + 130, _ax.Top);

            Controls.Add(_ax);
            Controls.Add(_ay);
            Controls.Add(_az);

            // Ham log kutusunun üst yarýsýný grafiðe ayýr.
            int eskiAlt = rtbRawLog.Bottom;
            _grafik.SetBounds(rtbRawLog.Left, rtbRawLog.Top,
                              rtbRawLog.Width, rtbRawLog.Height / 2);

            rtbRawLog.Top = _grafik.Bottom + 6;
            rtbRawLog.Height = eskiAlt - rtbRawLog.Top;

            Controls.Add(_grafik);
            _grafik.Paint += GrafikCiz;

            _portListesi.Location = new Point(rtbRawLog.Left, rtbRawLog.Bottom + 8);
            _yenile.Location = new Point(_portListesi.Right + 8, _portListesi.Top);
            _yenile.Height = _portListesi.Height;
            Controls.Add(_portListesi);
            Controls.Add(_yenile);
            ClientSize = new Size(ClientSize.Width, _yenile.Bottom + 12);

            _yenile.Click += (_, _) => PortlariYenile();
            PortlariYenile();
            _okumaZamanlayicisi.Tick += (_, _) =>
            {
                try
                {
                    string gelen = _port.ReadExisting();
                    if (gelen.Length > 0)
                    {
                        rtbRawLog.AppendText(gelen);

                        string[] satirlar = (_yarimSatir + gelen).Split('\n');
                        _yarimSatir = satirlar[^1];

                        for (int i = 0; i < satirlar.Length - 1; i++)
                        {
                            string satir = satirlar[i].TrimEnd('\r');
                            if (!satir.StartsWith("$LOG,"))
                                continue;

                            int potDegeri = -1;
                            int isikDegeri = -1;

                            foreach (string parca in satir.Split(','))
                            {
                                if (parca.StartsWith("POT:") && int.TryParse(parca[4..], out int p))
                                    potDegeri = p;

                                if (parca.StartsWith("LDR:") && int.TryParse(parca[4..], out int l))
                                    isikDegeri = l;
                            }

                            if (potDegeri is >= 0 and <= 100 && isikDegeri is >= 0 and <= 100)
                            {
                                if (_olcumler.Count == 60)
                                    _olcumler.Dequeue();

                                _olcumler.Enqueue((potDegeri, isikDegeri));
                                _grafik.Invalidate();
                            }

                            foreach (string alan in satir.Split(','))
                            {
                                if (alan.StartsWith("TEMP:"))
                                    _sicaklik.Text = $"Sýcaklýk: {alan[5..]} °C";
                                else if (alan.StartsWith("POT:"))
                                    _pot.Text = $"Pot: %{alan[4..]}";
                                else if (alan.StartsWith("LDR:"))
                                    _isik.Text = $"Iþýk: %{alan[4..]}";
                                else if (alan == "BTN:0")
                                    _buton.Text = "Buton: Basýlý";
                                else if (alan == "BTN:1")
                                    _buton.Text = "Buton: Serbest";
                                else if (alan.StartsWith("AX:"))
                                    _ax.Text = alan == "AX:ERR" ? "X: Okuma hatasý" : $"X: {alan[3..]} g";
                                else if (alan.StartsWith("AY:"))
                                    _ay.Text = alan == "AY:ERR" ? "Y: Okuma hatasý" : $"Y: {alan[3..]} g";
                                else if (alan.StartsWith("AZ:"))
                                    _az.Text = alan == "AZ:ERR" ? "Z: Okuma hatasý" : $"Z: {alan[3..]} g";
                            }
                        }
                    }
                }
                catch (Exception hata)
                {
                    _okumaZamanlayicisi.Stop();
                    _port.Close();
                    btnConnect.Text = "Baðlan";
                    MessageBox.Show("Seri baðlantý kesildi. " + hata.Message);
                }
            };

            FormClosed += (_, _) =>
            {
                _okumaZamanlayicisi.Dispose();
                _port.Dispose();
            };
        }
        private void GrafikCiz(object? sender, PaintEventArgs e)
        {
            var g = e.Graphics;
            int sol = 40;
            int sag = _grafik.ClientSize.Width - 12;
            int ust = 30;
            int alt = _grafik.ClientSize.Height - 22;
            if (sag <= sol || alt <= ust) return;

            g.DrawString("Pot (%)", Font, Brushes.RoyalBlue, sol, 4);
            g.DrawString("Iþýk (%)", Font, Brushes.ForestGreen, sol + 85, 4);

            int Y(int yuzde) => alt - yuzde * (alt - ust) / 100;

            foreach (int deger in new[] { 0, 50, 100 })
            {
                int y = Y(deger);
                g.DrawLine(Pens.LightGray, sol, y, sag, y);
                g.DrawString(deger.ToString(), Font, Brushes.DimGray, 2, y - 8);
            }

            g.DrawString("Son 60 ölçüm", Font, Brushes.DimGray, sol, alt + 2);

            var noktalar = _olcumler.ToArray();
            for (int i = 1; i < noktalar.Length; i++)
            {
                int x1 = sol + (i - 1) * (sag - sol) / 59;
                int x2 = sol + i * (sag - sol) / 59;

                g.DrawLine(Pens.RoyalBlue, x1, Y(noktalar[i - 1].Pot),
                                          x2, Y(noktalar[i].Pot));
                g.DrawLine(Pens.ForestGreen, x1, Y(noktalar[i - 1].Isik),
                                            x2, Y(noktalar[i].Isik));
            }
        }

        private void PortlariYenile()
        {
            string tercih = _portListesi.SelectedItem as string ?? _port.PortName;
            string[] portlar = System.IO.Ports.SerialPort.GetPortNames();
            Array.Sort(portlar);

            _portListesi.Items.Clear();
            _portListesi.Items.AddRange(portlar);

            if (_portListesi.Items.Contains(tercih))
                _portListesi.SelectedItem = tercih;
            else if (portlar.Length > 0)
                _portListesi.SelectedIndex = 0;
        }

        private void btnConnect_Click(object sender, EventArgs e)
        {
            if (_port.IsOpen)
            {
                _okumaZamanlayicisi.Stop();
                _port.Close();
                btnConnect.Text = "Baðlan";
                return;
            }

            try
            {
                _yarimSatir = "";
                if (_portListesi.SelectedItem is not string secilenPort)
                {
                    MessageBox.Show("Kartý USB’ye takýp Yenile düðmesine bas.");
                    return;
                }

                _port.PortName = secilenPort;
                _port.Open();
                _okumaZamanlayicisi.Start();
                btnConnect.Text = "Baðlantýyý Kes";
            }
            catch (Exception hata)
            {
                MessageBox.Show($"{_port.PortName} açýlamadý. {hata.Message}");
            }
        }
    }
}
