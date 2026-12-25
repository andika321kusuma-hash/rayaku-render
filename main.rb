require 'tmpdir'
require 'fileutils'
module Rayaku
  EXE = File.join(__dir__, 'rayaku.exe')

  def self.export(ents, tr, inherited, out)
    ents.each do |e|
      next if e.hidden? || !e.layer.visible?
      if e.is_a?(Sketchup::Face)
        m = e.material || inherited || e.back_material
        c = m ? m.color : Sketchup::Color.new(220, 220, 220)
        rgb = [c.red, c.green, c.blue].map { |v| (v / 255.0).round(4) }
        mesh = e.mesh(0)
        mesh.polygons.each do |poly|
          pts = poly.map { |i| mesh.point_at(i.abs).transform(tr).to_a.map { |v| (v.to_f * 0.0254).round(5) } }
          out.puts "tri #{pts.flatten.join(' ')} #{rgb.join(' ')} #{m ? m.alpha : 1.0}"
        end
      elsif e.is_a?(Sketchup::Group) || e.is_a?(Sketchup::ComponentInstance)
        export(e.definition.entities, tr * e.transformation, e.material || inherited, out)
      end
    end
  end

  def self.render(o)
    stop
    @dir = Dir.mktmpdir('rayaku')
    model = Sketchup.active_model
    view = model.active_view
    cam = view.camera
    return UI.messagebox('Aktifkan kamera Perspective dulu.') unless cam.perspective?
    w = o['width'].to_i.clamp(160, 3840)
    h = (w * view.vpheight / view.vpwidth.to_f).round
    fov = cam.fov
    unless cam.fov_is_height?
      aspect = cam.aspect_ratio > 0 ? cam.aspect_ratio : w / h.to_f
      fov = 2 * Math.atan(Math.tan(fov.degrees / 2) / aspect) * 180 / Math::PI
    end
    a = o['azimuth'].to_f.degrees
    el = o['elevation'].to_f.degrees
    File.open(File.join(@dir, 'scene.txt'), 'w') do |f|
      pos = [cam.eye, cam.target].map { |p| p.to_a.map { |v| v.to_f * 0.0254 } }
      f.puts "cam #{pos.flatten.join(' ')} #{cam.up.to_a.join(' ')} #{fov}"
      f.puts "sun #{Math.cos(el) * Math.cos(a)} #{Math.cos(el) * Math.sin(a)} #{Math.sin(el)} #{o['sun'].to_f} #{o['sky'].to_f} #{o['exposure'].to_f}"
      export(model.entities, Geom::Transformation.new, nil, f)
    end
    @pid = Process.spawn(EXE, 'scene.txt', 'hasil.bmp', w.to_s, h.to_s, o['samples'].to_i.clamp(1, 4096).to_s, chdir: @dir)
    Process.detach(@pid)
    @timer = UI.start_timer(1.0, true) { refresh }
  end

  def self.refresh
    img = File.join(@dir, 'hasil.bmp')
    return unless File.exist?(img)
    s, total = File.read(File.join(@dir, 'progress.txt')).split
    data = [File.binread(img)].pack('m0')
    @dlg.execute_script("show('data:image/bmp;base64,#{data}','#{s.to_i}/#{total.to_i}')")
    stop_timer if total && s == total
  rescue SystemCallError
    nil
  end

  def self.stop_timer
    UI.stop_timer(@timer) if @timer
    @timer = nil
  end

  def self.stop
    stop_timer
    FileUtils.touch(File.join(@dir, 'stop.txt')) if @dir
  end

  def self.save
    img = @dir && File.join(@dir, 'hasil.bmp')
    return UI.messagebox('Belum ada hasil render.') unless img && File.exist?(img)
    path = UI.savepanel('Simpan render', '', 'render.bmp')
    FileUtils.cp(img, path) if path
  end

  def self.open
    @dlg = UI::HtmlDialog.new(dialog_title: 'Rayaku Render', width: 1000, height: 700, preferences_key: 'rayaku')
    @dlg.set_file(File.join(__dir__, 'ui.html'))
    @dlg.add_action_callback('render') { |_, o| render(o) }
    @dlg.add_action_callback('stop') { |_| stop }
    @dlg.add_action_callback('save') { |_| save }
    @dlg.set_on_closed { stop }
    @dlg.show
  end

  unless file_loaded?(__FILE__)
    UI.menu('Extensions').add_item('Rayaku Render') { open }
    cmd = UI::Command.new('Rayaku Render') { open }
    icon = File.join(__dir__, 'icon.svg')
    cmd.small_icon = icon
    cmd.large_icon = icon
    cmd.tooltip = 'Rayaku Render'
    toolbar = UI::Toolbar.new('Rayaku Render')
    toolbar.add_item(cmd)
    toolbar.show
    file_loaded(__FILE__)
  end
end
