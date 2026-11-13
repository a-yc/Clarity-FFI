using Microsoft.Win32;
using System;
using System.Collections.Generic;
using System.Collections.ObjectModel;
using System.ComponentModel;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Net.Http;
using System.Text.Json;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Data;
using System.Windows.Input;

namespace ClarityUI
{
    public class FlagItem
    {
        public string Name { get; set; } = string.Empty;
        public string Value { get; set; } = string.Empty;
    }

    public partial class MainWindow : Window
    {
        private ObservableCollection<FlagItem> _flags = new ObservableCollection<FlagItem>();
        private ICollectionView _flagsView;
        private string _presetsDirectory;

        public MainWindow()
        {
            InitializeComponent();
            _flagsView = CollectionViewSource.GetDefaultView(_flags);
            _flagsView.Filter = FilterFlags;
            FlagsGrid.ItemsSource = _flagsView;

            // Setup local Presets folder
            _presetsDirectory = Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "Presets");
            if (!Directory.Exists(_presetsDirectory))
            {
                Directory.CreateDirectory(_presetsDirectory);
            }

            RefreshPresetsList();
            _ = UpdateFFlagsFileAsync();
        }

        // Window Controls
        private void TitleBar_MouseDown(object sender, MouseButtonEventArgs e)
        {
            if (e.ChangedButton == MouseButton.Left) DragMove();
        }
        private void Minimize_Click(object sender, RoutedEventArgs e) => WindowState = WindowState.Minimized;
        private void Close_Click(object sender, RoutedEventArgs e) => Close();

        // Drag & Drop Handlers
        private void Window_DragOver(object sender, DragEventArgs e)
        {
            e.Effects = e.Data.GetDataPresent(DataFormats.FileDrop) ? DragDropEffects.Copy : DragDropEffects.None;
            e.Handled = true;
        }

        private void Window_Drop(object sender, DragEventArgs e)
        {
            if (e.Data.GetDataPresent(DataFormats.FileDrop))
            {
                string[] files = (string[])e.Data.GetData(DataFormats.FileDrop);
                if (files.Length > 0 && files[0].EndsWith(".json", StringComparison.OrdinalIgnoreCase))
                {
                    LoadJsonFile(files[0]);
                }
            }
        }

        private void BrowseFile_Click(object sender, RoutedEventArgs e)
        {
            OpenFileDialog dialog = new OpenFileDialog
            {
                Filter = "JSON Files (*.json)|*.json|All Files (*.*)|*.*",
                Title = "Select FastFlag JSON File"
            };

            if (dialog.ShowDialog() == true)
            {
                LoadJsonFile(dialog.FileName);
            }
        }

        private void LoadJsonFile(string path)
        {
            try
            {
                string jsonContent = File.ReadAllText(path);
                using JsonDocument doc = JsonDocument.Parse(jsonContent);

                _flags.Clear();
                foreach (JsonProperty prop in doc.RootElement.EnumerateObject())
                {
                    _flags.Add(new FlagItem
                    {
                        Name = prop.Name,
                        Value = prop.Value.ToString()
                    });
                }

                DropOverlay.Visibility = _flags.Count > 0 ? Visibility.Collapsed : Visibility.Visible;
                StatusText.Text = $"Loaded: {Path.GetFileName(path)}  •  {_flags.Count} flags";
            }
            catch (Exception ex)
            {
                MessageBox.Show($"Failed to parse JSON:\n{ex.Message}", "Error", MessageBoxButton.OK, MessageBoxImage.Error);
            }
        }

        private void ClearFlags_Click(object sender, RoutedEventArgs e)
        {
            _flags.Clear();
            SearchBox.Text = string.Empty;
            DropOverlay.Visibility = Visibility.Visible;
            StatusText.Text = "Ready  •  0 flags loaded";
        }

        private void DeleteFlag_Click(object sender, RoutedEventArgs e)
        {
            if (FlagsGrid.SelectedItem is FlagItem selectedFlag)
            {
                _flags.Remove(selectedFlag);
                StatusText.Text = $"Removed flag  •  {_flags.Count} flags loaded";
                DropOverlay.Visibility = _flags.Count > 0 ? Visibility.Collapsed : Visibility.Visible;
            }
            else
            {
                MessageBox.Show("Please select a flag row to delete.", "Selection Required", MessageBoxButton.OK, MessageBoxImage.Warning);
            }
        }

        // Real-Time Search Filtering
        private void SearchBox_TextChanged(object sender, TextChangedEventArgs e)
        {
            SearchPlaceholder.Visibility = string.IsNullOrEmpty(SearchBox.Text) ? Visibility.Visible : Visibility.Collapsed;
            _flagsView.Refresh();
        }

        private bool FilterFlags(object obj)
        {
            if (string.IsNullOrWhiteSpace(SearchBox.Text)) return true;
            if (obj is FlagItem item)
            {
                string query = SearchBox.Text.Trim();
                return item.Name.Contains(query, StringComparison.OrdinalIgnoreCase) ||
                       item.Value.Contains(query, StringComparison.OrdinalIgnoreCase);
            }
            return false;
        }

        // Presets Management Logic
        private void RefreshPresetsList()
        {
            PresetsListBox.Items.Clear();
            if (Directory.Exists(_presetsDirectory))
            {
                string[] presetFiles = Directory.GetFiles(_presetsDirectory, "*.json");
                foreach (string file in presetFiles)
                {
                    PresetsListBox.Items.Add(Path.GetFileNameWithoutExtension(file));
                }
            }
        }

        private void SavePreset_Click(object sender, RoutedEventArgs e)
        {
            string presetName = PresetNameBox.Text.Trim();
            if (string.IsNullOrEmpty(presetName))
            {
                MessageBox.Show("Please enter a name for your preset.", "Preset Name Required", MessageBoxButton.OK, MessageBoxImage.Warning);
                return;
            }

            if (_flags.Count == 0)
            {
                MessageBox.Show("No flags loaded to save into a preset.", "Empty Grid", MessageBoxButton.OK, MessageBoxImage.Warning);
                return;
            }

            try
            {
                var outputDict = SerializeFlagsToDictionary();
                string filePath = Path.Combine(_presetsDirectory, $"{presetName}.json");

                var options = new JsonSerializerOptions { WriteIndented = true };
                File.WriteAllText(filePath, JsonSerializer.Serialize(outputDict, options));

                PresetNameBox.Text = string.Empty;
                RefreshPresetsList();
                MessageBox.Show($"Preset '{presetName}' saved successfully!", "Success", MessageBoxButton.OK, MessageBoxImage.Information);
            }
            catch (Exception ex)
            {
                MessageBox.Show($"Failed to save preset:\n{ex.Message}", "Error", MessageBoxButton.OK, MessageBoxImage.Error);
            }
        }

        private void LoadPreset_Click(object sender, RoutedEventArgs e)
        {
            if (PresetsListBox.SelectedItem == null)
            {
                MessageBox.Show("Please select a preset from the list to load.", "Selection Required", MessageBoxButton.OK, MessageBoxImage.Warning);
                return;
            }

            string presetName = PresetsListBox.SelectedItem.ToString();
            string filePath = Path.Combine(_presetsDirectory, $"{presetName}.json");

            if (File.Exists(filePath))
            {
                LoadJsonFile(filePath);
                StatusText.Text = $"Loaded Preset: {presetName}  •  {_flags.Count} flags";
            }
        }

        private void DeletePreset_Click(object sender, RoutedEventArgs e)
        {
            if (PresetsListBox.SelectedItem == null) return;

            string presetName = PresetsListBox.SelectedItem.ToString();
            string filePath = Path.Combine(_presetsDirectory, $"{presetName}.json");

            if (File.Exists(filePath))
            {
                File.Delete(filePath);
                RefreshPresetsList();
            }
        }

        // Helper to serialize flags safely with data types
        private Dictionary<string, object> SerializeFlagsToDictionary()
        {
            var outputDict = new Dictionary<string, object>();
            foreach (var flag in _flags)
            {
                if (string.IsNullOrWhiteSpace(flag.Name)) continue;

                if (int.TryParse(flag.Value, out int intVal))
                    outputDict[flag.Name] = intVal;
                else if (double.TryParse(flag.Value, out double doubleVal))
                    outputDict[flag.Name] = doubleVal;
                else if (bool.TryParse(flag.Value, out bool boolVal))
                    outputDict[flag.Name] = boolVal;
                else
                    outputDict[flag.Name] = flag.Value;
            }
            return outputDict;
        }

        // Safe Injection: Writes to an isolated preset file instead of original source
        private void InjectButton_Click(object sender, RoutedEventArgs e)
        {
            if (_flags.Count == 0)
            {
                MessageBox.Show("Load a JSON file or preset with flags first.", "Nothing to Inject", MessageBoxButton.OK, MessageBoxImage.Warning);
                return;
            }

            try
            {
                var outputDict = SerializeFlagsToDictionary();

                // SAFE FILE WRITING: Always writes to a secure isolated injection preset file
                string safeInjectionPath = Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "active_injection_preset.json");

                var options = new JsonSerializerOptions { WriteIndented = true };
                File.WriteAllText(safeInjectionPath, JsonSerializer.Serialize(outputDict, options));

                string backendPath = Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "backend.exe");
                if (File.Exists(backendPath))
                {
                    Process.Start(new ProcessStartInfo
                    {
                        FileName = backendPath,
                        Arguments = $"\"{safeInjectionPath}\"",
                        UseShellExecute = true
                    });
                    StatusText.Text = $"Injected {_flags.Count} flags safely via active_injection_preset.json";
                }
                else
                {
                    MessageBox.Show($"Flags written safely to:\n{safeInjectionPath}\n\n(backend.exe not found in directory)", "Isolated Build Ready", MessageBoxButton.OK, MessageBoxImage.Information);
                }
            }
            catch (Exception ex)
            {
                MessageBox.Show($"Injection failed:\n{ex.Message}", "Error", MessageBoxButton.OK, MessageBoxImage.Error);
            }
        }

        // Automatic fflags.hpp Updater from Weao & imtheo
        private async Task UpdateFFlagsFileAsync()
        {
            using (HttpClient client = new HttpClient())
            {
                try
                {
                    string versionApiUrl = "https://weao.xyz/api/versions/current";
                    string jsonResponse = await client.GetStringAsync(versionApiUrl);

                    using (JsonDocument doc = JsonDocument.Parse(jsonResponse))
                    {
                        JsonElement root = doc.RootElement;
                        string windowsVersion = root.GetProperty("Windows").GetString();

                        if (string.IsNullOrEmpty(windowsVersion)) return;

                        string offsetsUrl = $"https://offsets.imtheo.lol/{windowsVersion}/fflags.hpp";

                        string fflagsContent = await client.GetStringAsync(offsetsUrl);

                        string localFilePath = Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "fflags.hpp");
                        await File.WriteAllTextAsync(localFilePath, fflagsContent);
                    }
                }
                catch (Exception ex)
                {
                    System.Diagnostics.Debug.WriteLine($"Failed to update fflags.hpp: {ex.Message}");
                }
            }
        }
    }
}