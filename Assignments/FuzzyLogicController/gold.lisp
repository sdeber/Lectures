(require "mcclim")
(in-package :clim-user)
(load "flc.lisp")
(defclass coordinate-sys ()
  ((origin :accessor origin :initarg :origin-pos)
   (unit-length-x :accessor unit-length-x :initarg :unit-length-x)
   (unit-length-y :accessor unit-length-y :initarg :unit-length-y)
   (unit-value-x :accessor unit-value-x :initarg :unit-value-x)
   (unit-value-y :accessor unit-value-y :initarg :unit-value-y)))

(defvar coord (make-instance 'coordinate-sys
			     :origin-pos (make-point  10 1000)
			     :unit-length-x 50
			     :unit-length-y 10))

(define-application-frame main ()
  ((defuzzy-func :initform #'mom)
   (ranking-func :initform #'ranking-mom))
  (:panes
   (graph :application)
   (set-point-pane
    (make-pane 'text-field 
	       :value "500"))
   (num-of-iteration (make-pane 'text-field
				:value "45"))
   (initial-pressure-pane (make-pane 'text-field))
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
	      (3/4 graph)
	      (1/4 (vertically ()
		     ;(make-pane 'title-pane
			;	:display-string "Set Point")
		     set-point-pane
		     ;(make-pane 'title-pane
			;	:display-string "Initial Pressure")
		     initial-pressure-pane
		     ;(make-pane 'title-pane
			;	:display-string "# of iteration")
		     num-of-iteration
		     choose-func
		     (make-pane 'push-button :label "Select a Rule file"
				:id 'select)
		     run-button))))))

(defun choose-defuzzyfunc (button value)
  (with-slots (defuzzy-func ranking-func)
      (gadget-client button)
    (if (eql (gadget-id value) 'mom)
	(setf defuzzy-func #'mom
	      ranking-func #'ranking-mom)
	(setf defuzzy-func #'coa
	      ranking-func #'ranking-coa))))

(defun draw-cooridnate-sys (stream coordinate-system)
  (draw-point steam (origin coordinate-system)))

(defun drawline (startx starty endx endy coordinate-sys stream)
  (flet ((get-real-coord (x axis)
	   (cond
	     ((eql axis 'x) (+ (point-x (origin coordinate-sys))
			       (* x (unit-length-x coordinate-sys))))
	     ((eql axis 'y) (- (point-y (origin coordinate-sys))
			       (* x (unit-length-y coordinate-sys)))))))
    (let ((real-startx (get-real-coord startx 'x))
	  (real-starty (get-real-coord starty 'y))
	  (real-endx (get-real-coord endx 'x))
	  (real-endy (get-real-coord endy 'y)))
      (draw-line* stream real-startx real-starty real-endx real-endy :line-thickness 1))))

(defmethod activate-callback ((gadget push-button)
			      (client main)
			      (id (eql 'select)))
  (let ((graph (get-frame-pane client 'graph)))
    (accepting-values (:own-window t)
      (format graph "~A" (accept 'integer :prompt "enter")))))

(defmethod activate-callback ((gadget push-button)
			      (client main)
			      (id (eql 'run)))
  (macrolet ((get-value (frame pane-name)
	       `(parse-integer (gadget-value (get-frame-pane
					      ,frame
					      ,pane-name)))))
    (with-slots (defuzzy-func ranking-func) client
     (let* ((output-pane (get-frame-pane client 'graph))
	    (set-point (get-value client 'set-point-pane))
	    (num (get-value client 'num-of-iteration))
	    (P (get-value client 'initial-pressure-pane))
	    (PE (- P set-point))
	    (CPE 0))
       (dotimes (time num)
	 (draw-arc-c output-pane p time coord)
	 (setf P (+ (plant (controller rule-list PE CPE defuzzy-func ranking-func))
		    P)
	       CPE (- (- P set-point) PE)
	       PE (- P set-point)))))))

(let ((previous nil))
  (defun draw-arc-c (stream current time coord)
    (if (not (null previous))
	(drawline (1- time) previous time current coord stream))
    (setq previous current)))

  
  



