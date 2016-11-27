(require "mcclim")
(in-package :clim-user)
(defclass coordinate-sys ()
  ((origin :accessor origin :initarg :origin-pos)
   (unit-length-x :accessor unit-length-x :initarg :unit-length-x)
   (unit-length-y :accessor unit-length-y :initarg :unit-length-y)
   (unit-value-x :accessor unit-value-x :initarg :unit-value-x)
   (unit-value-y :accessor unit-value-y :initarg :unit-value-y)))

(defvar coord (make-instance 'coordinate-sys
			     :origin-pos (make-point 0 800)
			     :unit-length-x 20
			     :unit-length-y 5))

(define-application-frame main ()
  ((defuzzy-func :initform #'mom)
   (ranking-func :initform #'ranking-mom))
  (:panes
   (graph :application)
   (log-pane :application)
   (choose-func (with-radio-box  (:value-changed-callback 'choose-defuzzyfunc)
		  (radio-box-current-selection
		   (make-pane 'toggle-button
			      :label "Mean of Maxima"
			      :id 'mom))
		  (make-pane 'toggle-button
			     :label "Center of Area"
			     :id 'coa)))
   (run-button (make-pane 'push-button
			  :id 'run
			  :label "Run")))
  (:layouts
   (default (horizontally ()
	      (3/4 (vertically ()
		     (4/5 graph)
		     (1/5 log-pane)))
	      (1/4 (vertically ()
		     choose-func
		     run-button
		     (make-pane 'push-button :id 'clear
				:label "Clear")))))))

(defun choose-defuzzyfunc (button value)
  (with-slots (defuzzy-func ranking-func)
      (gadget-client button)
    (if (eql (gadget-id value) 'mom)
	(setf defuzzy-func #'mom
	      ranking-func #'ranking-mom)
	(setf defuzzy-func #'coa
	      ranking-func #'ranking-coa))))

(defun drawline (startx starty endx endy coordinate-sys stream)
  (flet ((get-real-coord (x axis)
	   (cond
	     ((eql axis 'x) (+ (point-x (origin coordinate-sys))
			       (* x (unit-length-x coordinate-sys))))
	     ((eql axis 'y) (- (point-y (origin coordinate-sys))
			       (* x (unit-length-y coordinate-sys))
			       -2000)))))
    (let ((real-startx (get-real-coord startx 'x))
	  (real-starty (get-real-coord starty 'y))
	  (real-endx (get-real-coord endx 'x))
	  (real-endy (get-real-coord endy 'y)))
      (draw-line* stream real-startx real-starty real-endx real-endy :line-thickness 1))))

(defmethod activate-callback ((gadget push-button)
			      (client main)
			      (id (eql 'clear)))
  (let ((graph (get-frame-pane client 'graph))
	(log (get-frame-pane client 'log-pane)))
    (window-clear graph)
    (window-clear log)))

(defmethod activate-callback ((gadget push-button)
			      (client main)
			      (id (eql 'run)))
  (with-slots (defuzzy-func ranking-func) client
    (let ((output-pane (get-frame-pane client 'graph))
	  (set-point 0)
	  (num 0)
	  (P 0)
	  (PE 0)
	  (CPE 0)
	  (rule-file nil)
	  (rule-list nil))
      (accepting-values (t :own-window t)
	(setq set-point (accept 'integer :prompt "Set Point"
				:default 500))
	(terpri *query-io*)
	(setq num (accept 'integer :prompt "# of iteration"
			  :default 45))
	(terpri *query-io*)
	(setq P (accept 'integer :prompt "Initial Pressure"))
	(terpri *query-io*)
	(setq rule-file (accept 'pathname :prompt "Rule File")))
      (setq rule-list (read-rule (open rule-file)))
      (setq PE (- P set-point))
      (drawline 0 500 100 500 coord output-pane)
      (dotimes (time num)
	(draw-arc-c output-pane p time coord)
	(setf P (+ (plant (controller rule-list PE CPE defuzzy-func ranking-func))
		   P)
	      CPE (- (- P set-point) PE)
	      PE (- P set-point))
	(format t "P:~A PE:~A CPE:~A Time:~A~%" P PE CPE time)))))


(let ((previous nil))
  (defun draw-arc-c (stream current time coord)
    (if (not (null previous))
	(drawline (1- time) previous time current coord stream))
    (setq previous current)))

  
  



