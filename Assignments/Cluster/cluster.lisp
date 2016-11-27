(require "mcclim")
(in-package :clim-user)
(defvar initial-cluster-list nil)
(defvar set-of-points nil)
(defvar distance-matrix nil)

;;Randomly generate "num" points whose x and y coordinate is in
;;the range 0 to "x-range" and 0 to "y-range" respectively.
;;It is guaranteed that there is no duplication, but the actual
;;number of points may be less than "num".
(defun generate-points (x-range y-range num)
  (setf set-of-points
     (let ((tmp (make-array num)))
       (loop for x from 0 below num
	  do (setf (aref tmp x) (cons (random x-range)
				      (random y-range)))
	  finally (return (delete-duplicates tmp :test #'equal))))))

;;Create a array of distance.
(defun generate-distance (num-of-points)
  (setf distance-matrix
	(make-array `(,num-of-points ,num-of-points)
		    :initial-element 0)))

;;Calculate the distance between two points.
(defun Eucilean (p1 p2)
  (sqrt (+ (expt (- (car p1) (car p2))
		 2)
	   (expt (- (cdr p1) (cdr p2))
		 2))))

(defun initialize-distance-matrix (num-of-points)
  (loop for x from 0 below num-of-points
       do (loop for y from 0 below num-of-points
	       do (setf (aref distance-matrix x y)
			(Eucilean (aref set-of-points x)
				  (aref set-of-points y))))))

;; The implementation of these algorithms are not optimized
;; for speed, instead, I try to make the code shorter.
;; The following functions just calculate the distance between
;; two clusters.
(defun single-linkage (c1 c2 nothing)
  (declare (ignore nothing))
  (loop for x1 in c1
     minimize (loop for x2 in c2
		 minimize (aref distance-matrix x1 x2))))

;; the value 0 is used to denote that cluster c1 and c2 are the
;; same cluster.
(defun complete-linkage (c1 c2 nothing)
  (declare (ignore nothing))
  (if (equal c1 c2)
      0
      (loop for x1 in c1
	 maximize (loop for x2 in c2
		     maximize (aref distance-matrix x1 x2)))))

(defun average-linkage (c1 c2 nothing)
  (declare (ignore nothing))
  (if (equal c1 c2)
      0
      (loop for x1 in c1
	 sum (loop for x2 in c2
		sum (aref distance-matrix x1 x2))
	 into tmp
	 finally (return (/ tmp (+ (length c1)
				   (length c2)))))))

(defun cluster-square-error (cluster)
  (multiple-value-bind (centroid-x centroid-y)
      (loop for p in cluster
	 sum (car (aref set-of-points p))
	 into sum-of-x
	 sum (cdr (aref set-of-points p))
	 into sum-of-y
	 finally (return (values (/ sum-of-x (length cluster))
				 (/ sum-of-y (length cluster)))))
    
    (loop for p in cluster
       sum (+ (expt (- (car (aref set-of-points p))
		       centroid-x)
		    2)
	      (expt (- (cdr (aref set-of-points p))
		       centroid-y)
		    2)))))

(defun ward (c1 c2 cluster-list)
  (if (equal c1 c2)
      0
      (loop for cluster in cluster-list
	   unless (null cluster)
	   sum (cluster-square-error cluster) into total
	   finally (return (+ (cluster-square-error (append c1 c2))
			      (- total (+ (cluster-square-error c1)
					  (cluster-square-error c2))))))))
	   
			 
(defun merge-cluster (c1 c2 cluster-list)
  (let* ((new-cluster (append c1 c2))
	 (new-cluster-list (remove c1
				   (remove c2 cluster-list
					   :test #'equal)
				   :test #'equal)))
    (push new-cluster new-cluster-list)
    new-cluster-list))

;; This function is a "general" engine. It looks for the closest two
;; clusters according to different distance messure and merge them into
;; one cluster.
(defun search-and-merge (cluster-list distance-function)
  (do* ((tmp cluster-list)
	(x (pop tmp) (pop tmp))
	(result-x x)
	(result-y nil)
	(minimal nil))
       ((null x) (merge-cluster result-x result-y cluster-list))
    (multiple-value-bind (cluster distance)
	(do* ((tmp cluster-list)
	      (y (pop tmp) (pop tmp))
	      (distance 0)
	      (minimal nil)
	      (result nil))
	     ((null y) (values result minimal))
	  (setf distance (funcall distance-function x y cluster-list))
	  (cond ((= 0 distance)) ;; this just denotes x and y are the same cluster
		((null minimal) (setf minimal distance
				      result y))
		((<= distance minimal) 
		 (setf minimal distance result y))))
      (cond
	((null minimal) (setf minimal distance
			      result-y cluster))
	((<= distance minimal) (setf minimal distance
				    result-y cluster
				    result-x x))))))


(defun run (cluster-list distance-func)
  (let ((new-cluster-list
	 (search-and-merge cluster-list distance-func)))
    (if (= 1 (list-length new-cluster-list))
	(list new-cluster-list)
	(append (list new-cluster-list) (run new-cluster-list distance-func)))))

;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;;                 Here starts the GUI part.                      ;;

(define-application-frame main ()
  (result
   init-cluster-list
   (distance-func :initform #'single-linkage)
   (leftover :initform nil))
  (:panes
   (graph-win :application
	      :scroll-bars nil)
   (result-win :application
	       :scroll-bars t)
   (control-win (vertically ()
		  (with-radio-box (:value-changed-callback 'change-algorithm)
		    (radio-box-current-selection 
		     (make-pane 'toggle-button :label "Single-linkage" :id 'single))
		    (make-pane 'toggle-button :label "Complete-linkage" :id 'complete)
		    (make-pane 'toggle-button :label "Average-linkage" :id 'average)
		    (make-pane 'toggle-button :label "Ward" :id 'ward))
		  (make-pane 'push-button :label "Initialize" :id 'init)
		  (make-pane 'push-button :label "Run" :id 'run)
		  (make-pane 'push-button :label "Next" :id 'next))))
  (:layouts
   (defualt
       (vertically ()
	 (1/2 (horizontally ()
		(3/4 graph-win)
		(1/4 control-win)))
	 (1/2 result-win)))))

(defmethod activate-callback ((button push-button)
			      (client main)
			      (gadget-id (eql 'init)))
  (with-slots (init-cluster-list) client
    (generate-points 700 300 30)
    (let ((num-of-points (length set-of-points))
	  (output-pane (get-frame-pane client 'graph-win)))
      (window-clear output-pane)
      (generate-distance num-of-points)
      (initialize-distance-matrix num-of-points)
      (setf (slot-value client 'init-cluster-list)
	    (loop for x below num-of-points collect (list x)))
      (loop for (x) in init-cluster-list 
	 do (draw-point* output-pane
			 (car (aref set-of-points x))
			 (cdr (aref set-of-points x))
			 :line-thickness 6
			 :ink +red+)))))

(defmethod activate-callback ((button push-button)
			      (client main)
			      (gadget-id (eql 'run)))
  (with-slots (result leftover init-cluster-list distance-func)
      client
    (setf result (run init-cluster-list distance-func)
	  leftover result)))


(defmethod activate-callback ((button push-button)
			      (client main)
			      (gadget-id (eql 'next)))
  (with-slots (result leftover) client
    (let ((output-pane (get-frame-pane client 'result-win))
	  (graph (get-frame-pane client 'graph-win))
	  (showing-cluster-list (car leftover)))
      (window-clear output-pane)
      (loop for cluster in showing-cluster-list
	 do (loop for point1 in cluster
	       and point2 in (cdr cluster)
	       do (if (not (null point2))
		      (draw-line* graph
				  (car (aref set-of-points point1))
				  (cdr (aref set-of-points point1))
				  (car (aref set-of-points point2))
				  (cdr (aref set-of-points point2))
				  :ink +black+
				  :line-thickness 2))))
      (show-result output-pane showing-cluster-list set-of-points)
      (setf leftover (cdr leftover)))))

(defun change-algorithm (button value)
  (let ((main-frame (gadget-client button)))
    (with-slots (distance-func) main-frame
      (cond
	((eql (gadget-id value) 'single) (setf distance-func #'single-linkage))
	((eql (gadget-id value) 'complete) (setf distance-func #'complete-linkage))
	((eql (gadget-id value) 'average) (setf distance-func #'average-linkage))
	((eql (gadget-id value) 'ward) (setf distance-func #'ward))))))

(defun show-by-column (stream cluster set-of-points)
  (formatting-table (stream)
    (formatting-column (stream)
      (loop for x in cluster
	 do (formatting-cell (stream)
	      (format stream "(~A,~A)"
		      (car (aref set-of-points x))
		      (cdr (aref set-of-points x))))))))
  

(defun show-result (stream cluster-list set-of-points)
  (let* ((length (list-length cluster-list))
	 (no-of-rows (ceiling (/ length 12)))
	 (count 0))
    (formatting-table (stream) 
      (dotimes (x no-of-rows)
	(formatting-row (stream)
	  (loop for x from (1+ count) to (+ count 12)
	       unless (>= x (1+ length))
	       do (formatting-cell (stream)
		    (format t "Cluster ~A" x))))
	(formatting-row (stream)
	  (loop for col from 1 to 12
	       unless (= count length)
	      do (progn (formatting-cell (stream)
			  (show-by-column stream
					  (nth count cluster-list)
					  set-of-points))
			(incf count))))))))
(defun start ()
  (in-package :clim-user)
  (run-frame-top-level (make-application-frame 'main)))
