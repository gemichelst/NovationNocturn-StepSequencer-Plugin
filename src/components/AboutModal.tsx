import React, { useEffect } from 'react';
import { ExternalLink, Github, User, X } from 'lucide-react';

interface AboutModalProps {
  open: boolean;
  version: string;
  onClose: () => void;
}

export const AboutModal: React.FC<AboutModalProps> = ({ open, version, onClose }) => {
  useEffect(() => {
    if (!open) return;
    const onKeyDown = (e: KeyboardEvent) => {
      if (e.key === 'Escape') onClose();
    };
    window.addEventListener('keydown', onKeyDown);
    return () => window.removeEventListener('keydown', onKeyDown);
  }, [open, onClose]);

  if (!open) return null;

  return (
    <div
      className="fixed inset-0 z-50 flex items-center justify-center p-4 bg-black/75 backdrop-blur-sm"
      role="dialog"
      aria-modal="true"
      aria-labelledby="about-modal-title"
      onClick={onClose}
    >
      <div
        className="w-full max-w-lg rounded-2xl bg-zinc-900 border border-zinc-700 shadow-2xl overflow-hidden"
        onClick={(e) => e.stopPropagation()}
      >
        {/* Header */}
        <div className="px-6 py-4 border-b border-zinc-800 flex items-center justify-between gap-4">
          <div className="flex items-baseline gap-2.5">
            <h2
              id="about-modal-title"
              className="text-lg font-semibold tracking-tight text-zinc-100"
            >
              NOCTURN.sequencer
            </h2>
            <span className="font-mono text-xs font-medium text-amber-300">v{version}</span>
          </div>
          <button
            type="button"
            onClick={onClose}
            aria-label="Close about dialog"
            title="Close (Esc)"
            className="p-1.5 rounded-lg text-zinc-400 hover:text-zinc-100 hover:bg-zinc-800 transition-colors"
          >
            <X className="w-4 h-4" />
          </button>
        </div>

        {/* Developer Profile */}
        <div className="p-6 space-y-5">
          <div className="flex items-center gap-4">
            {/* Developer avatar placeholder (swap with real photo when attached) */}
            <div
              className="w-16 h-16 rounded-2xl bg-zinc-950 border border-amber-400/50 flex flex-col items-center justify-center shrink-0 text-amber-300"
              title="Developer portrait placeholder — attach photo to replace"
            >
              <User className="w-7 h-7" />
              <span className="text-[9px] font-mono text-zinc-500 mt-0.5">doerd</span>
            </div>
            <div className="space-y-1">
              <div className="text-base font-semibold text-zinc-100">
                gemichelst <span className="text-zinc-400 font-normal">aka</span>{' '}
                <span className="text-amber-300">doerd</span>
              </div>
              <p className="text-xs text-zinc-400 leading-relaxed">
                Developer &amp; creator of NOCTURN.sequencer — hardware step sequencer, MIDI/OSC
                mapping workbench, and LaunchDaemon tooling for the Novation Nocturn.
              </p>
            </div>
          </div>

          {/* Links & Brand Logos (clean vector SVG placeholders until official SVGs are attached) */}
          <div className="space-y-2.5">
            <a
              href="https://doerd.de"
              target="_blank"
              rel="noopener noreferrer"
              className="flex items-center justify-between gap-3 rounded-xl bg-zinc-950 hover:bg-zinc-800/80 border border-zinc-800 hover:border-amber-400/50 px-4 py-3 transition-colors group"
            >
              <div className="flex items-center gap-3.5 min-w-0">
                {/* doerd.de SVG logo placeholder */}
                <svg
                  viewBox="0 0 40 40"
                  className="w-9 h-9 shrink-0 rounded-lg"
                  aria-hidden="true"
                >
                  <rect width="40" height="40" rx="8" fill="#18181b" stroke="#f59e0b" strokeWidth="1.5" />
                  <path
                    d="M12 20c0-4.4 3.6-8 8-8h3v16h-3c-4.4 0-8-3.6-8-8Z"
                    fill="none"
                    stroke="#fbbf24"
                    strokeWidth="2.2"
                  />
                  <circle cx="27" cy="20" r="2.2" fill="#f59e0b" />
                </svg>
                <div className="min-w-0">
                  <div className="text-sm font-semibold text-zinc-100 group-hover:text-amber-300 transition-colors">
                    doerd.de
                  </div>
                  <div className="text-[11px] font-mono text-zinc-500 truncate">
                    https://doerd.de
                  </div>
                </div>
              </div>
              <ExternalLink className="w-4 h-4 text-zinc-500 group-hover:text-amber-300 shrink-0" />
            </a>

            <a
              href="https://buntepanther.com"
              target="_blank"
              rel="noopener noreferrer"
              className="flex items-center justify-between gap-3 rounded-xl bg-zinc-950 hover:bg-zinc-800/80 border border-zinc-800 hover:border-cyan-400/50 px-4 py-3 transition-colors group"
            >
              <div className="flex items-center gap-3.5 min-w-0">
                {/* buntepanther.com SVG logo placeholder */}
                <svg
                  viewBox="0 0 40 40"
                  className="w-9 h-9 shrink-0 rounded-lg"
                  aria-hidden="true"
                >
                  <rect width="40" height="40" rx="8" fill="#18181b" stroke="#22d3ee" strokeWidth="1.5" />
                  <path
                    d="M11 26 L15 12 L20 18 L25 12 L29 26 Z"
                    fill="none"
                    stroke="#22d3ee"
                    strokeWidth="2"
                    strokeLinejoin="round"
                  />
                  <circle cx="17" cy="22" r="1.4" fill="#f59e0b" />
                  <circle cx="23" cy="22" r="1.4" fill="#fb7185" />
                </svg>
                <div className="min-w-0">
                  <div className="text-sm font-semibold text-zinc-100 group-hover:text-cyan-300 transition-colors">
                    buntepanther.com
                  </div>
                  <div className="text-[11px] font-mono text-zinc-500 truncate">
                    https://buntepanther.com
                  </div>
                </div>
              </div>
              <ExternalLink className="w-4 h-4 text-zinc-500 group-hover:text-cyan-300 shrink-0" />
            </a>

            <a
              href="https://github.com/gemichelst/NovationNocturnSequencer"
              target="_blank"
              rel="noopener noreferrer"
              className="flex items-center justify-between gap-3 rounded-xl bg-zinc-950 hover:bg-zinc-800/80 border border-zinc-800 hover:border-zinc-500 px-4 py-3 transition-colors group"
            >
              <div className="flex items-center gap-3.5 min-w-0">
                <div className="w-9 h-9 rounded-lg bg-zinc-900 border border-zinc-700 flex items-center justify-center shrink-0">
                  <Github className="w-5 h-5 text-zinc-200" />
                </div>
                <div className="min-w-0">
                  <div className="text-sm font-semibold text-zinc-100 group-hover:text-zinc-50 transition-colors">
                    GitHub Repository
                  </div>
                  <div className="text-[11px] font-mono text-zinc-500 truncate">
                    github.com/gemichelst/NovationNocturnSequencer
                  </div>
                </div>
              </div>
              <ExternalLink className="w-4 h-4 text-zinc-500 group-hover:text-zinc-200 shrink-0" />
            </a>
          </div>

          <div className="pt-2 border-t border-zinc-800 flex items-center justify-between gap-3 text-[11px] text-zinc-500">
            <span>NOCTURN.sequencer · v{version}</span>
            <button
              type="button"
              onClick={onClose}
              className="px-3 py-1.5 rounded-lg bg-zinc-800 hover:bg-zinc-700 text-zinc-200 text-xs font-medium transition-colors"
            >
              Close
            </button>
          </div>
        </div>
      </div>
    </div>
  );
};
